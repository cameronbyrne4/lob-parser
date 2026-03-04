// src/lob_engine.cpp
// Implementation of LOBEngine: dispatch ITCH messages to order map and price ladder.

#include "itch/lob_engine.hpp"

#include "itch/decoder.hpp"

namespace itch {

void LOBEngine::process_message(std::span<const std::byte> raw) noexcept {
    if (raw.empty()) {
        return;
    }
    const char type = static_cast<char>(raw[0]);

    switch (type) {
    case 'A': {
        auto msg = decode_add_order(raw);
        OrderEntry e{};
        e.order_ref = msg.order_ref_number;
        e.price     = msg.price;
        e.qty       = msg.shares;
        e.side      = static_cast<std::uint8_t>(msg.buy_sell_indicator);
        order_map_.insert(e);
        lob_.add_order(msg.buy_sell_indicator, msg.price, msg.shares);
        break;
    }
    case 'F': {
        auto msg = decode_add_order_mpid(raw);
        OrderEntry e{};
        e.order_ref = msg.order_ref_number;
        e.price     = msg.price;
        e.qty       = msg.shares;
        e.side      = static_cast<std::uint8_t>(msg.buy_sell_indicator);
        order_map_.insert(e);
        lob_.add_order(msg.buy_sell_indicator, msg.price, msg.shares);
        break;
    }
    case 'E': {
        auto msg = decode_order_executed(raw);
        if (auto* e = order_map_.find(msg.order_ref_number)) {
            lob_.cancel_order(static_cast<char>(e->side), e->price, msg.executed_shares);
            if (e->qty <= msg.executed_shares) {
                order_map_.erase(msg.order_ref_number);
            } else {
                e->qty -= msg.executed_shares;
            }
        }
        break;
    }
    case 'C': {
        auto msg = decode_order_executed_with_price(raw);
        if (auto* e = order_map_.find(msg.order_ref_number)) {
            lob_.cancel_order(static_cast<char>(e->side), e->price, msg.executed_shares);
            if (e->qty <= msg.executed_shares) {
                order_map_.erase(msg.order_ref_number);
            } else {
                e->qty -= msg.executed_shares;
            }
        }
        break;
    }
    case 'X': {
        auto msg = decode_order_cancel(raw);
        if (auto* e = order_map_.find(msg.order_ref_number)) {
            lob_.cancel_order(static_cast<char>(e->side), e->price, msg.canceled_shares);
            if (e->qty <= msg.canceled_shares) {
                order_map_.erase(msg.order_ref_number);
            } else {
                e->qty -= msg.canceled_shares;
            }
        }
        break;
    }
    case 'D': {
        auto msg = decode_order_delete(raw);
        if (auto* e = order_map_.find(msg.order_ref_number)) {
            lob_.cancel_order(static_cast<char>(e->side), e->price, e->qty);
            order_map_.erase(msg.order_ref_number);
        }
        break;
    }
    case 'U': {
        auto msg = decode_order_replace(raw);
        if (auto* e = order_map_.find(msg.original_order_ref)) {
            lob_.cancel_order(static_cast<char>(e->side), e->price, e->qty);
            order_map_.erase(msg.original_order_ref);
        }
        // Insert replacement with new ref, price, shares; side unchanged from original if known.
        OrderEntry replacement{};
        replacement.order_ref = msg.new_order_ref;
        replacement.price     = msg.price;
        replacement.qty       = msg.shares;
        // If we had original, reuse its side; otherwise assume buy for now.
        if (auto* orig = order_map_.find(msg.new_order_ref)) {
            replacement.side = orig->side;
        } else {
            replacement.side = static_cast<std::uint8_t>('B');
        }
        order_map_.insert(replacement);
        lob_.add_order(static_cast<char>(replacement.side), replacement.price, replacement.qty);
        break;
    }
    default:
        // Other message types do not directly affect book state here.
        break;
    }
}

}  // namespace itch

