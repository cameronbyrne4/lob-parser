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

struct AddOrderMpidMessage {
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t timestamp;
    std::uint64_t order_ref_number;
    char          buy_sell_indicator;
    std::uint32_t shares;
    char          stock[8];
    std::uint32_t price;
    char          attribution[4];
};

struct OrderExecutedMessage {
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t timestamp;
    std::uint64_t order_ref_number;
    std::uint32_t executed_shares;
    std::uint64_t match_number;
};

struct OrderExecutedWithPriceMessage {
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t timestamp;
    std::uint64_t order_ref_number;
    std::uint32_t executed_shares;
    std::uint64_t match_number;
    char          printable;      // 'Y' or 'N'
    std::uint32_t execution_price;
};

struct OrderCancelMessage {
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t timestamp;
    std::uint64_t order_ref_number;
    std::uint32_t canceled_shares;
};

struct OrderDeleteMessage {
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t timestamp;
    std::uint64_t order_ref_number;
};

struct OrderReplaceMessage {
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t timestamp;
    std::uint64_t original_order_ref;
    std::uint64_t new_order_ref;
    std::uint32_t shares;
    std::uint32_t price;
};

struct TradeMessage {
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t timestamp;
    std::uint64_t order_ref_number;
    char          buy_sell_indicator;
    std::uint32_t shares;
    char          stock[8];
    std::uint32_t price;
    std::uint64_t match_number;
};

struct CrossTradeMessage {
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t timestamp;
    std::uint64_t shares;
    char          stock[8];
    std::uint32_t cross_price;
    std::uint64_t match_number;
    char          cross_type;
};

struct BrokenTradeMessage {
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t timestamp;
    std::uint64_t match_number;
};

struct NoiiMessage {
    std::uint16_t stock_locate;
    std::uint16_t tracking_number;
    std::uint64_t timestamp;
    std::uint64_t paired_shares;
    std::uint64_t imbalance_shares;
    char          imbalance_direction;
    char          stock[8];
    std::uint32_t far_price;
    std::uint32_t near_price;
    std::uint32_t reference_price;
    char          cross_type;
    char          price_variation_indicator;
};

}  // namespace itch

#endif  // ITCH_MESSAGES_HPP
