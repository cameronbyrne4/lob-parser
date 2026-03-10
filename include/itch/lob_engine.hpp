// lob_engine.hpp
// Ties together decoder, order map, and price ladder into a LOB engine.

#ifndef ITCH_LOB_ENGINE_HPP
#define ITCH_LOB_ENGINE_HPP

#include "itch/order_map.hpp"
#include "itch/price_ladder.hpp"
#include "itch/decoder.hpp"

#include <cstddef>
#include <span>

namespace itch {

template <std::size_t OrderMapCapacity>
class LOBEngine {
public:
    using MapType = OrderMap<OrderMapCapacity>;

    LOBEngine() = default;

    void process_message(std::span<const std::byte> raw) noexcept;

    const LOB& lob() const noexcept { return lob_; }

private:
    LOB     lob_{};
    MapType order_map_{};
};

template <std::size_t OrderMapCapacity>
void LOBEngine<OrderMapCapacity>::process_message(std::span<const std::byte> raw) noexcept {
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
            if (e->qty <= msg.executed_shares) {
                lob_.cancel_order(static_cast<char>(e->side), e->price, e->qty);
                order_map_.erase(msg.order_ref_number);
            } else {
                lob_.reduce_order_qty(static_cast<char>(e->side), e->price, msg.executed_shares);
                e->qty -= msg.executed_shares;
            }
        }
        break;
    }
    case 'C': {
        auto msg = decode_order_executed_with_price(raw);
        if (auto* e = order_map_.find(msg.order_ref_number)) {
            if (e->qty <= msg.executed_shares) {
                lob_.cancel_order(static_cast<char>(e->side), e->price, e->qty);
                order_map_.erase(msg.order_ref_number);
            } else {
                lob_.reduce_order_qty(static_cast<char>(e->side), e->price, msg.executed_shares);
                e->qty -= msg.executed_shares;
            }
        }
        break;
    }
    case 'X': {
        auto msg = decode_order_cancel(raw);
        if (auto* e = order_map_.find(msg.order_ref_number)) {
            if (e->qty <= msg.canceled_shares) {
                lob_.cancel_order(static_cast<char>(e->side), e->price, e->qty);
                order_map_.erase(msg.order_ref_number);
            } else {
                lob_.reduce_order_qty(static_cast<char>(e->side), e->price, msg.canceled_shares);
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
            const auto side = static_cast<char>(e->side);
            lob_.cancel_order(side, e->price, e->qty);
            order_map_.erase(msg.original_order_ref);

            OrderEntry replacement{};
            replacement.order_ref = msg.new_order_ref;
            replacement.price     = msg.price;
            replacement.qty       = msg.shares;
            replacement.side      = static_cast<std::uint8_t>(side);
            order_map_.insert(replacement);
            lob_.add_order(side, replacement.price, replacement.qty);
        }
        break;
    }
    default:
        break;
    }
}

}  // namespace itch

#endif  // ITCH_LOB_ENGINE_HPP

