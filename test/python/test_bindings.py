import os

import pyitch


def make_add_order(side: str, order_ref: int, shares: int, price_ticks: int) -> bytes:
    """
    Build a binary Add Order ('A') message matching the ITCH 5.0 spec:
    [0]  = 'A'
    [1:3]  stock locate (uint16 big-endian)
    [3:5]  tracking number (uint16 big-endian)
    [5:11] timestamp (6 bytes, ignored by test)
    [11:19] order ref (uint64 big-endian)
    [19]   side ('B' or 'S')
    [20:24] shares (uint32 big-endian)
    [24:32] stock (8 bytes)
    [32:36] price (uint32 big-endian)
    """
    buf = bytearray(36)
    buf[0] = ord("A")
    buf[1:3] = (1).to_bytes(2, "big")
    buf[3:5] = (1).to_bytes(2, "big")
    buf[5:11] = (1).to_bytes(6, "big")
    buf[11:19] = order_ref.to_bytes(8, "big")
    buf[19] = ord(side)
    buf[20:24] = shares.to_bytes(4, "big")
    buf[24:32] = b"AAPL    "
    buf[32:36] = price_ticks.to_bytes(4, "big")
    return bytes(buf)


def test_add_order_updates_best_bid_and_level():
    engine = pyitch.LOBEngine()

    raw = make_add_order("B", order_ref=42, shares=100, price_ticks=10_000)
    engine.process_message(raw)

    lob = engine.lob()
    assert lob.best_bid_price == 10_000

    idx = lob.price_to_index("B", 10_000)
    assert idx >= 0

    level = lob.bid_level(idx)
    assert level.price == 10_000
    assert level.total_qty == 100
    assert level.order_count == 1


def make_order_executed(order_ref: int, executed_shares: int) -> bytes:
    """
    Build a binary Order Executed ('E') message matching the ITCH 5.0 spec:
    [0]    = 'E'
    [1:3]  stock locate (uint16 big-endian)
    [3:5]  tracking number (uint16 big-endian)
    [5:11] timestamp (6 bytes, ignored by test)
    [11:19] order ref (uint64 big-endian)
    [19:23] executed shares (uint32 big-endian)
    [23:31] match number (uint64 big-endian)
    """
    buf = bytearray(31)
    buf[0] = ord("E")
    buf[1:3] = (1).to_bytes(2, "big")
    buf[3:5] = (1).to_bytes(2, "big")
    buf[5:11] = (1).to_bytes(6, "big")
    buf[11:19] = order_ref.to_bytes(8, "big")
    buf[19:23] = executed_shares.to_bytes(4, "big")
    buf[23:31] = (1).to_bytes(8, "big")
    return bytes(buf)


def test_partial_execute_reduces_qty_but_keeps_order_count():
    engine = pyitch.LOBEngine()

    raw_add = make_add_order("B", order_ref=42, shares=100, price_ticks=10_000)
    engine.process_message(raw_add)

    raw_exec = make_order_executed(order_ref=42, executed_shares=40)
    engine.process_message(raw_exec)

    lob = engine.lob()
    idx = lob.price_to_index("B", 10_000)
    assert idx >= 0
    level = lob.bid_level(idx)
    assert level.total_qty == 60
    assert level.order_count == 1

