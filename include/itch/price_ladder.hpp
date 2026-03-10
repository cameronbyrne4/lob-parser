// price_ladder.hpp
// Flat, cache-friendly price ladder and LOB representation.

#ifndef ITCH_PRICE_LADDER_HPP
#define ITCH_PRICE_LADDER_HPP

#include <array>
#include <cstdint>

namespace itch {

struct alignas(64) PriceLevel {
    std::int64_t  price{0};
    std::int64_t  total_qty{0};
    std::uint32_t order_count{0};
    std::uint32_t _pad[11]{};  // pad to 64 bytes (one cache line)
};

static_assert(sizeof(PriceLevel) == 64, "PriceLevel must be exactly one cache line");

struct LOB {
    static constexpr std::size_t DEPTH = 512;

    std::array<PriceLevel, DEPTH> bids{};
    std::array<PriceLevel, DEPTH> asks{};

    std::int64_t best_bid_price{0};
    std::int64_t best_ask_price{0};
    std::int64_t tick_size{1};

    // Reference prices used to map absolute prices to ladder indices.
    std::int64_t ref_bid_price{0};
    std::int64_t ref_ask_price{0};

    // Map a price to an index on the specified side.
    // Returns -1 if the price is out of range or not aligned to tick_size.
    int price_to_index(char side, std::int64_t price) const noexcept;

    // Add quantity at the given price/side.
    void add_order(char side, std::int64_t price, std::uint32_t qty) noexcept;

    // Reduce aggregated quantity at the given price/side WITHOUT changing order_count.
    // Use this for partial executions / partial cancels where the order remains live.
    void reduce_order_qty(char side, std::int64_t price, std::uint32_t qty) noexcept;

    // Cancel quantity at the given price/side.
    // This is modeled as removing ONE order from the level (order_count -= 1).
    void cancel_order(char side, std::int64_t price, std::uint32_t qty) noexcept;

private:
    int bid_index(std::int64_t price) const noexcept;
    int ask_index(std::int64_t price) const noexcept;
    void update_best_bid_after_cancel() noexcept;
    void update_best_ask_after_cancel() noexcept;
    // Shift ladder so new best is at index 0 (call before updating ref_* and adding).
    void shift_bids_up(std::int64_t delta) noexcept;
    void shift_asks_up(std::int64_t delta) noexcept;
};

inline int LOB::bid_index(std::int64_t price) const noexcept {
    if (tick_size <= 0 || ref_bid_price == 0) {
        return -1;
    }
    auto diff = ref_bid_price - price;
    if (diff < 0 || diff % tick_size != 0) {
        return -1;
    }
    auto idx = static_cast<std::int64_t>(diff / tick_size);
    if (idx < 0 || idx >= static_cast<std::int64_t>(DEPTH)) {
        return -1;
    }
    return static_cast<int>(idx);
}

inline int LOB::ask_index(std::int64_t price) const noexcept {
    if (tick_size <= 0 || ref_ask_price == 0) {
        return -1;
    }
    auto diff = price - ref_ask_price;
    if (diff < 0 || diff % tick_size != 0) {
        return -1;
    }
    auto idx = static_cast<std::int64_t>(diff / tick_size);
    if (idx < 0 || idx >= static_cast<std::int64_t>(DEPTH)) {
        return -1;
    }
    return static_cast<int>(idx);
}

inline int LOB::price_to_index(char side, std::int64_t price) const noexcept {
    return (side == 'B') ? bid_index(price) : ask_index(price);
}

inline void LOB::shift_bids_up(std::int64_t delta) noexcept {
    if (delta <= 0 || static_cast<std::size_t>(delta) >= DEPTH) {
        return;
    }
    const auto d = static_cast<std::size_t>(delta);
    for (std::size_t i = DEPTH; i > d; --i) {
        bids[i - 1] = bids[i - 1 - d];
    }
    for (std::size_t i = 0; i < d; ++i) {
        bids[i] = PriceLevel{};
    }
}

inline void LOB::shift_asks_up(std::int64_t delta) noexcept {
    if (delta <= 0 || static_cast<std::size_t>(delta) >= DEPTH) {
        return;
    }
    const auto d = static_cast<std::size_t>(delta);
    for (std::size_t i = DEPTH; i > d; --i) {
        asks[i - 1] = asks[i - 1 - d];
    }
    for (std::size_t i = 0; i < d; ++i) {
        asks[i] = PriceLevel{};
    }
}

inline void LOB::add_order(char side, std::int64_t price, std::uint32_t qty) noexcept {
    if (qty == 0 || tick_size <= 0) {
        return;
    }

    if (side == 'B') {
        if (ref_bid_price == 0) {
            ref_bid_price = price;
        } else if (price > ref_bid_price) {
            // New best bid: shift ladder so new best is at index 0.
            auto delta = (price - ref_bid_price) / tick_size;
            if (delta > 0 && (ref_bid_price + delta * tick_size) == price) {
                shift_bids_up(delta);
                ref_bid_price = price;
            }
        }
        int idx = bid_index(price);
        if (idx < 0) {
            return;
        }
        auto& level = bids[static_cast<std::size_t>(idx)];
        level.price = price;
        level.total_qty += qty;
        level.order_count += 1;

        if (price > best_bid_price || best_bid_price == 0) {
            best_bid_price = price;
        }
    } else if (side == 'S') {
        if (ref_ask_price == 0) {
            ref_ask_price = price;
        } else if (price < ref_ask_price) {
            // New best ask: shift ladder so new best is at index 0.
            auto delta = (ref_ask_price - price) / tick_size;
            if (delta > 0 && (ref_ask_price - delta * tick_size) == price) {
                shift_asks_up(delta);
                ref_ask_price = price;
            }
        }
        int idx = ask_index(price);
        if (idx < 0) {
            return;
        }
        auto& level = asks[static_cast<std::size_t>(idx)];
        level.price = price;
        level.total_qty += qty;
        level.order_count += 1;

        if (best_ask_price == 0 || price < best_ask_price) {
            best_ask_price = price;
        }
    }
}

inline void LOB::update_best_bid_after_cancel() noexcept {
    best_bid_price = 0;
    for (const auto& level : bids) {
        if (level.order_count > 0 && level.price > best_bid_price) {
            best_bid_price = level.price;
        }
    }
}

inline void LOB::update_best_ask_after_cancel() noexcept {
    best_ask_price = 0;
    for (const auto& level : asks) {
        if (level.order_count > 0 && (best_ask_price == 0 || level.price < best_ask_price)) {
            best_ask_price = level.price;
        }
    }
}

inline void LOB::reduce_order_qty(char side, std::int64_t price, std::uint32_t qty) noexcept {
    if (qty == 0 || tick_size <= 0) {
        return;
    }

    if (side == 'B') {
        int idx = bid_index(price);
        if (idx < 0) {
            return;
        }
        auto& level = bids[static_cast<std::size_t>(idx)];
        if (level.order_count == 0) {
            return;
        }
        auto to_remove = static_cast<std::int64_t>(qty);
        if (to_remove > level.total_qty) {
            to_remove = level.total_qty;
        }
        level.total_qty -= to_remove;
        if (level.total_qty == 0 && price == best_bid_price) {
            update_best_bid_after_cancel();
        }
    } else if (side == 'S') {
        int idx = ask_index(price);
        if (idx < 0) {
            return;
        }
        auto& level = asks[static_cast<std::size_t>(idx)];
        if (level.order_count == 0) {
            return;
        }
        auto to_remove = static_cast<std::int64_t>(qty);
        if (to_remove > level.total_qty) {
            to_remove = level.total_qty;
        }
        level.total_qty -= to_remove;
        if (level.total_qty == 0 && price == best_ask_price) {
            update_best_ask_after_cancel();
        }
    }
}

inline void LOB::cancel_order(char side, std::int64_t price, std::uint32_t qty) noexcept {
    if (qty == 0 || tick_size <= 0) {
        return;
    }

    if (side == 'B') {
        int idx = bid_index(price);
        if (idx < 0) {
            return;
        }
        auto& level = bids[static_cast<std::size_t>(idx)];
        if (level.order_count == 0) {
            return;
        }
        auto to_remove = static_cast<std::int64_t>(qty);
        if (to_remove > level.total_qty) {
            to_remove = level.total_qty;
        }
        level.total_qty -= to_remove;
        level.order_count -= 1;
        if (level.order_count == 0) {
            level.price = 0;
        }
        if (price == best_bid_price && level.order_count == 0) {
            update_best_bid_after_cancel();
        }
    } else if (side == 'S') {
        int idx = ask_index(price);
        if (idx < 0) {
            return;
        }
        auto& level = asks[static_cast<std::size_t>(idx)];
        if (level.order_count == 0) {
            return;
        }
        auto to_remove = static_cast<std::int64_t>(qty);
        if (to_remove > level.total_qty) {
            to_remove = level.total_qty;
        }
        level.total_qty -= to_remove;
        level.order_count -= 1;
        if (level.order_count == 0) {
            level.price = 0;
        }
        if (price == best_ask_price && level.order_count == 0) {
            update_best_ask_after_cancel();
        }
    }
}

}  // namespace itch

#endif  // ITCH_PRICE_LADDER_HPP
