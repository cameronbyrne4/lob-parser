import asyncio

import pytest
from fastapi.testclient import TestClient

from lob_viz.main import app


client = TestClient(app)


def test_health_endpoint():
    resp = client.get("/health")
    assert resp.status_code == 200
    data = resp.json()
    assert data.get("status") == "ok"


@pytest.mark.asyncio
async def test_lob_websocket_connects_and_sends_snapshot():
    # Use TestClient's websocket support to open a connection and receive one message.
    with client.websocket_connect("/ws/lob/TEST") as ws:
        data = ws.receive_json()
        # Initial best bid/ask will be zero until the engine is fed real data.
        assert data["symbol"] == "TEST"
        assert "best_bid" in data
        assert "best_ask" in data

