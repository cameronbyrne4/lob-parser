// src/decoder.cpp
// Core ITCH 5.0 message decoding primitives and per-message decode functions.

#include "itch/decoder.hpp"

#include <bit>      // std::bit_cast
#include <cstddef>  // std::byte
#include <cstring>  // std::memcpy

namespace itch {

namespace {

// Byte-swap helpers (big-endian -> host little-endian on x86_64).
[[nodiscard]] inline constexpr std::uint32_t bswap32(std::uint32_t x) noexcept {
    return __builtin_bswap32(x);
}

[[nodiscard]] inline constexpr std::uint64_t bswap64(std::uint64_t x) noexcept {
    return __builtin_bswap64(x);
}

// Read big-endian 32-bit integer from buffer at given offset.
[[nodiscard]] inline std::uint32_t read_be32(const std::byte* buf, std::size_t offset) noexcept {
    std::uint32_t tmp{};
    std::memcpy(&tmp, buf + offset, sizeof(tmp));
    return bswap32(tmp);
}

// Read big-endian 64-bit integer from buffer at given offset.
[[nodiscard]] inline std::uint64_t read_be64(const std::byte* buf, std::size_t offset) noexcept {
    std::uint64_t tmp{};
    std::memcpy(&tmp, buf + offset, sizeof(tmp));
    return bswap64(tmp);
}
// ITCH uses 6-byte timestamps (nanoseconds since midnight).
// Convert a big-endian 6-byte value to a 64-bit integer.
[[nodiscard]] inline std::uint64_t read_be48_timestamp(const std::byte* buf, std::size_t offset) noexcept {
    std::uint64_t tmp = 0;
    std::uint8_t bytes[6]{};
    std::memcpy(bytes, buf + offset, 6);
    for (int i = 0; i < 6; ++i) {
        tmp = (tmp << 8) | static_cast<std::uint64_t>(bytes[i]);
    }
    return tmp;
}

}  // namespace

SystemEventMessage decode_system_event(std::span<const std::byte> buf) noexcept {
    // Layout:
    // [0]     = message type 'S'
    // [1..2]  = stock locate
    // [3..4]  = tracking number
    // [5..10] = timestamp (6 bytes)
    // [11]    = event code

    constexpr std::size_t expected_size = 12;
    SystemEventMessage msg{};

    if (buf.size() < expected_size) {
        return msg;
    }

    const auto* data = buf.data();
    msg.stock_locate    = static_cast<std::uint16_t>(read_be32(data, 1) >> 16);
    msg.tracking_number = static_cast<std::uint16_t>(read_be32(data, 3) >> 16);
    msg.timestamp       = read_be48_timestamp(data, 5);
    msg.event_code      = static_cast<char>(buf[11]);
    return msg;
}

AddOrderMessage decode_add_order(std::span<const std::byte> buf) noexcept {
    // Expected layout (from ITCH 5.0 spec), bytes relative to start of message:
    // [0]      = message type 'A'
    // [1..2]   = stock locate
    // [3..4]   = tracking number
    // [5..10]  = timestamp (6 bytes, big-endian)
    // [11..18] = order reference number (8 bytes, big-endian)
    // [19]     = buy/sell indicator
    // [20..23] = shares (4 bytes, big-endian)
    // [24..31] = stock (8 bytes, ASCII, space padded)
    // [32..35] = price (4 bytes, big-endian, Price(4))

    constexpr std::size_t expected_size = 36;
    AddOrderMessage msg{};

    if (buf.size() < expected_size) {
        return msg;
    }

    const auto* data = buf.data();

    // Read 2-byte fields by reading a 32-bit big-endian value and discarding
    // the low 16 bits to avoid unaligned access and keep the helpers simple.
    msg.stock_locate    = static_cast<std::uint16_t>(read_be32(data, 1) >> 16);
    msg.tracking_number = static_cast<std::uint16_t>(read_be32(data, 3) >> 16);
    msg.timestamp       = read_be48_timestamp(data, 5);
    msg.order_ref_number = read_be64(data, 11);
    msg.buy_sell_indicator = static_cast<char>(buf[19]);
    msg.shares          = read_be32(data, 20);
    std::memcpy(msg.stock, data + 24, sizeof msg.stock);
    msg.price           = read_be32(data, 32);

    return msg;
}

AddOrderMpidMessage decode_add_order_mpid(std::span<const std::byte> buf) noexcept {
    // Layout is identical to AddOrder with an extra 4-byte attribution at the end.
    constexpr std::size_t expected_size = 40;
    AddOrderMpidMessage msg{};

    if (buf.size() < expected_size) {
        return msg;
    }

    const auto* data = buf.data();

    msg.stock_locate    = static_cast<std::uint16_t>(read_be32(data, 1) >> 16);
    msg.tracking_number = static_cast<std::uint16_t>(read_be32(data, 3) >> 16);
    msg.timestamp       = read_be48_timestamp(data, 5);
    msg.order_ref_number = read_be64(data, 11);
    msg.buy_sell_indicator = static_cast<char>(buf[19]);
    msg.shares          = read_be32(data, 20);
    std::memcpy(msg.stock, data + 24, sizeof msg.stock);
    msg.price           = read_be32(data, 32);
    std::memcpy(msg.attribution, data + 36, sizeof msg.attribution);

    return msg;
}

OrderExecutedMessage decode_order_executed(std::span<const std::byte> buf) noexcept {
    constexpr std::size_t expected_size = 31;
    OrderExecutedMessage msg{};
    if (buf.size() < expected_size) {
        return msg;
    }
    const auto* data = buf.data();
    msg.stock_locate     = static_cast<std::uint16_t>(read_be32(data, 1) >> 16);
    msg.tracking_number  = static_cast<std::uint16_t>(read_be32(data, 3) >> 16);
    msg.timestamp        = read_be48_timestamp(data, 5);
    msg.order_ref_number = read_be64(data, 11);
    msg.executed_shares  = read_be32(data, 19);
    msg.match_number     = read_be64(data, 23);
    return msg;
}

OrderExecutedWithPriceMessage decode_order_executed_with_price(std::span<const std::byte> buf) noexcept {
    constexpr std::size_t expected_size = 36;
    OrderExecutedWithPriceMessage msg{};
    if (buf.size() < expected_size) {
        return msg;
    }
    const auto* data = buf.data();
    msg.stock_locate     = static_cast<std::uint16_t>(read_be32(data, 1) >> 16);
    msg.tracking_number  = static_cast<std::uint16_t>(read_be32(data, 3) >> 16);
    msg.timestamp        = read_be48_timestamp(data, 5);
    msg.order_ref_number = read_be64(data, 11);
    msg.executed_shares  = read_be32(data, 19);
    msg.match_number     = read_be64(data, 23);
    msg.printable        = static_cast<char>(buf[31]);
    msg.execution_price  = read_be32(data, 32);
    return msg;
}

OrderCancelMessage decode_order_cancel(std::span<const std::byte> buf) noexcept {
    constexpr std::size_t expected_size = 23;
    OrderCancelMessage msg{};
    if (buf.size() < expected_size) {
        return msg;
    }
    const auto* data = buf.data();
    msg.stock_locate     = static_cast<std::uint16_t>(read_be32(data, 1) >> 16);
    msg.tracking_number  = static_cast<std::uint16_t>(read_be32(data, 3) >> 16);
    msg.timestamp        = read_be48_timestamp(data, 5);
    msg.order_ref_number = read_be64(data, 11);
    msg.canceled_shares  = read_be32(data, 19);
    return msg;
}

OrderDeleteMessage decode_order_delete(std::span<const std::byte> buf) noexcept {
    constexpr std::size_t expected_size = 19;
    OrderDeleteMessage msg{};
    if (buf.size() < expected_size) {
        return msg;
    }
    const auto* data = buf.data();
    msg.stock_locate     = static_cast<std::uint16_t>(read_be32(data, 1) >> 16);
    msg.tracking_number  = static_cast<std::uint16_t>(read_be32(data, 3) >> 16);
    msg.timestamp        = read_be48_timestamp(data, 5);
    msg.order_ref_number = read_be64(data, 11);
    return msg;
}

OrderReplaceMessage decode_order_replace(std::span<const std::byte> buf) noexcept {
    constexpr std::size_t expected_size = 35;
    OrderReplaceMessage msg{};
    if (buf.size() < expected_size) {
        return msg;
    }
    const auto* data = buf.data();
    msg.stock_locate       = static_cast<std::uint16_t>(read_be32(data, 1) >> 16);
    msg.tracking_number    = static_cast<std::uint16_t>(read_be32(data, 3) >> 16);
    msg.timestamp          = read_be48_timestamp(data, 5);
    msg.original_order_ref = read_be64(data, 11);
    msg.new_order_ref      = read_be64(data, 19);
    msg.shares             = read_be32(data, 27);
    msg.price              = read_be32(data, 31);
    return msg;
}

TradeMessage decode_trade(std::span<const std::byte> buf) noexcept {
    constexpr std::size_t expected_size = 44;
    TradeMessage msg{};
    if (buf.size() < expected_size) {
        return msg;
    }
    const auto* data = buf.data();
    msg.stock_locate     = static_cast<std::uint16_t>(read_be32(data, 1) >> 16);
    msg.tracking_number  = static_cast<std::uint16_t>(read_be32(data, 3) >> 16);
    msg.timestamp        = read_be48_timestamp(data, 5);
    msg.order_ref_number = read_be64(data, 11);
    msg.buy_sell_indicator = static_cast<char>(buf[19]);
    msg.shares           = read_be32(data, 20);
    std::memcpy(msg.stock, data + 24, sizeof msg.stock);
    msg.price            = read_be32(data, 32);
    msg.match_number     = read_be64(data, 36);
    return msg;
}

CrossTradeMessage decode_cross_trade(std::span<const std::byte> buf) noexcept {
    constexpr std::size_t expected_size = 40;
    CrossTradeMessage msg{};
    if (buf.size() < expected_size) {
        return msg;
    }
    const auto* data = buf.data();
    msg.stock_locate    = static_cast<std::uint16_t>(read_be32(data, 1) >> 16);
    msg.tracking_number = static_cast<std::uint16_t>(read_be32(data, 3) >> 16);
    msg.timestamp       = read_be48_timestamp(data, 5);
    msg.shares          = read_be64(data, 11);
    std::memcpy(msg.stock, data + 19, sizeof msg.stock);
    msg.cross_price     = read_be32(data, 27);
    msg.match_number    = read_be64(data, 31);
    msg.cross_type      = static_cast<char>(buf[39]);
    return msg;
}

BrokenTradeMessage decode_broken_trade(std::span<const std::byte> buf) noexcept {
    constexpr std::size_t expected_size = 19;
    BrokenTradeMessage msg{};
    if (buf.size() < expected_size) {
        return msg;
    }
    const auto* data = buf.data();
    msg.stock_locate    = static_cast<std::uint16_t>(read_be32(data, 1) >> 16);
    msg.tracking_number = static_cast<std::uint16_t>(read_be32(data, 3) >> 16);
    msg.timestamp       = read_be48_timestamp(data, 5);
    msg.match_number    = read_be64(data, 11);
    return msg;
}

NoiiMessage decode_noii(std::span<const std::byte> buf) noexcept {
    constexpr std::size_t expected_size = 50;
    NoiiMessage msg{};
    if (buf.size() < expected_size) {
        return msg;
    }
    const auto* data = buf.data();
    msg.stock_locate       = static_cast<std::uint16_t>(read_be32(data, 1) >> 16);
    msg.tracking_number    = static_cast<std::uint16_t>(read_be32(data, 3) >> 16);
    msg.timestamp          = read_be48_timestamp(data, 5);
    msg.paired_shares      = read_be64(data, 11);
    msg.imbalance_shares   = read_be64(data, 19);
    msg.imbalance_direction = static_cast<char>(buf[27]);
    std::memcpy(msg.stock, data + 28, sizeof msg.stock);
    msg.far_price          = read_be32(data, 36);
    msg.near_price         = read_be32(data, 40);
    msg.reference_price    = read_be32(data, 44);
    msg.cross_type         = static_cast<char>(buf[48]);
    msg.price_variation_indicator = static_cast<char>(buf[49]);
    return msg;
}

}  // namespace itch
