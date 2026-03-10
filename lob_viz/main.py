from __future__ import annotations

import asyncio
import random
import sys
from pathlib import Path
from typing import Any, Dict

from fastapi import FastAPI, WebSocket, WebSocketDisconnect

# Ensure pyitch (built in build/debug) is importable when run from project root.
_build_debug = Path(__file__).resolve().parent.parent / "build" / "debug"
if _build_debug.exists() and str(_build_debug) not in sys.path:
    sys.path.insert(0, str(_build_debug))

import pyitch


app = FastAPI(title="ITCH LOB Backend", version="0.1.0")

# Single long-lived engine instance.
engine = pyitch.LOBEngine()


@app.get("/health")
async def health() -> Dict[str, Any]:
    return {"status": "ok"}


async def simulate_order_flow() -> None:
    """
    Drive the engine with synthetic, low-latency order flow so the UI looks alive.
    Prices jitter around a mid, with both bids and asks being added continuously.
    """
    base_price = 100_00  # $100.00 in ticks
    lob = engine.lob()
    lob.tick_size = 1

    while True:
        side = "B" if random.random() < 0.5 else "S"
        offset = random.randint(-40, 40)
        price_ticks = max(1, base_price + offset)
        shares = random.choice([50, 100, 200, 500])
        order_ref = random.randint(1, 1_000_000)

        buf = bytearray(36)
        buf[0] = ord("A")
        buf[1:3] = (1).to_bytes(2, "big")
        buf[3:5] = (1).to_bytes(2, "big")
        buf[5:11] = (1).to_bytes(6, "big")
        buf[11:19] = order_ref.to_bytes(8, "big")
        buf[19] = ord(side)
        buf[20:24] = shares.to_bytes(4, "big")
        buf[24:32] = b"SIMUL   "
        buf[32:36] = price_ticks.to_bytes(4, "big")

        engine.process_message(bytes(buf))

        # Occasional tiny random walk of mid-price to mimic regime shifts.
        if random.random() < 0.01:
            base_price = max(50_00, base_price + random.randint(-20, 20))

        await asyncio.sleep(0.01)  # ~100Hz message rate


@app.on_event("startup")
async def _on_startup() -> None:
    # Fire-and-forget simulator; if it crashes it won't take down FastAPI.
    asyncio.create_task(simulate_order_flow())

@app.websocket("/ws/lob/{symbol}")
async def lob_websocket(websocket: WebSocket, symbol: str) -> None:
    await websocket.accept()
    try:
        while True:
            lob = engine.lob()
            levels = 20

            bids = []
            asks = []

            for i in range(levels):
                lvl = lob.bid_level(i)
                if lvl.order_count > 0 and lvl.price > 0:
                    bids.append(
                        {
                            "price": lvl.price / 10_000,
                            "qty": lvl.total_qty,
                        }
                    )

            for i in range(levels):
                lvl = lob.ask_level(i)
                if lvl.order_count > 0 and lvl.price > 0:
                    asks.append(
                        {
                            "price": lvl.price / 10_000,
                            "qty": lvl.total_qty,
                        }
                    )

            snapshot = {
                "symbol": symbol,
                "best_bid": lob.best_bid_price / 10_000,
                "best_ask": lob.best_ask_price / 10_000,
                "bids": bids,
                "asks": asks,
            }
            await websocket.send_json(snapshot)
            await asyncio.sleep(0.1)
    except WebSocketDisconnect:
        return


# Run with: uvicorn lob_viz.main:app --reload (from project root)

