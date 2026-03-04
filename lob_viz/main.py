from __future__ import annotations

import asyncio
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


@app.websocket("/ws/lob/{symbol}")
async def lob_websocket(websocket: WebSocket, symbol: str) -> None:
    await websocket.accept()
    try:
        while True:
            lob = engine.lob()
            snapshot = {
                "symbol": symbol,
                "best_bid": lob.best_bid_price / 10_000,
                "best_ask": lob.best_ask_price / 10_000,
            }
            await websocket.send_json(snapshot)
            await asyncio.sleep(0.1)
    except WebSocketDisconnect:
        return


# Run with: uvicorn lob_viz.main:app --reload (from project root)

