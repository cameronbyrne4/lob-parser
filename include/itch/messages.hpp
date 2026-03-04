// messages.hpp
// Parsed NASDAQ TotalView-ITCH 5.0 message structs (host-endian).

#ifndef ITCH_MESSAGES_HPP
#define ITCH_MESSAGES_HPP

#include <cstdint>

namespace itch {

struct SystemEventMessage {
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t timestamp;  // nanoseconds since midnight
    char          event_code;
};

struct AddOrderMessage {
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t timestamp;
    std::uint64_t order_ref_number;
    char          buy_sell_indicator;
    std::uint32_t shares;
    char          stock[8];
    std::uint32_t price;
};

// Additional ITCH 5.0 message structs will be added here as the
// decoder implementation is filled out.

}  // namespace itch

#endif  // ITCH_MESSAGES_HPP
