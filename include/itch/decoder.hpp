// decoder.hpp
// Public API for NASDAQ TotalView-ITCH 5.0 message decoding.

#ifndef ITCH_DECODER_HPP
#define ITCH_DECODER_HPP

#include "itch/messages.hpp"

#include <cstddef>
#include <span>

namespace itch {

// Decode a System Event message ('S').
[[nodiscard]] SystemEventMessage decode_system_event(std::span<const std::byte> buf) noexcept;

// Decode an Add Order message ('A') from a raw ITCH buffer.
// Expects buf to contain the message type byte at offset 0 and the
// rest of the ITCH Add Order payload following the specification.
[[nodiscard]] AddOrderMessage decode_add_order(std::span<const std::byte> buf) noexcept;

// Decode Add Order with MPID Attribution ('F').
[[nodiscard]] AddOrderMpidMessage decode_add_order_mpid(std::span<const std::byte> buf) noexcept;

// Decode order lifecycle messages.
[[nodiscard]] OrderExecutedMessage decode_order_executed(std::span<const std::byte> buf) noexcept;
[[nodiscard]] OrderExecutedWithPriceMessage decode_order_executed_with_price(std::span<const std::byte> buf) noexcept;
[[nodiscard]] OrderCancelMessage decode_order_cancel(std::span<const std::byte> buf) noexcept;
[[nodiscard]] OrderDeleteMessage decode_order_delete(std::span<const std::byte> buf) noexcept;
[[nodiscard]] OrderReplaceMessage decode_order_replace(std::span<const std::byte> buf) noexcept;

// Decode trade-related messages.
[[nodiscard]] TradeMessage decode_trade(std::span<const std::byte> buf) noexcept;
[[nodiscard]] CrossTradeMessage decode_cross_trade(std::span<const std::byte> buf) noexcept;
[[nodiscard]] BrokenTradeMessage decode_broken_trade(std::span<const std::byte> buf) noexcept;

// Decode NOII ('I').
[[nodiscard]] NoiiMessage decode_noii(std::span<const std::byte> buf) noexcept;

}  // namespace itch

#endif  // ITCH_DECODER_HPP

