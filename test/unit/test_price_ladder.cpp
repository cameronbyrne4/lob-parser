#include <gtest/gtest.h>

#include "itch/price_ladder.hpp"

using namespace itch;

TEST(PriceLadderTest, AddOrderUpdatesBestBidAndAggregatesQty) {
    LOB lob;
    lob.tick_size = 1;

    lob.add_order('B', 100, 50);
    lob.add_order('B', 100, 25);

    EXPECT_EQ(lob.best_bid_price, 100);

    int idx = lob.price_to_index('B', 100);
    ASSERT_GE(idx, 0);

    const auto& level = lob.bids[static_cast<std::size_t>(idx)];
    EXPECT_EQ(level.price, 100);
    EXPECT_EQ(level.total_qty, 75);
    EXPECT_EQ(level.order_count, 2u);
}

TEST(PriceLadderTest, AddOrderUpdatesBestAsk) {
    LOB lob;
    lob.tick_size = 1;

    lob.add_order('S', 105, 10);
    lob.add_order('S', 103, 5);

    EXPECT_EQ(lob.best_ask_price, 103);

    int idx = lob.price_to_index('S', 103);
    ASSERT_GE(idx, 0);
    const auto& level = lob.asks[static_cast<std::size_t>(idx)];
    EXPECT_EQ(level.total_qty, 5);
}

TEST(PriceLadderTest, CancelOrderReducesQtyAndClearsBest) {
    LOB lob;
    lob.tick_size = 1;

    lob.add_order('B', 100, 50);
    lob.add_order('B', 99, 20);

    int idx_best = lob.price_to_index('B', 100);
    int idx_second = lob.price_to_index('B', 99);
    ASSERT_GE(idx_best, 0);
    ASSERT_GE(idx_second, 0);

    EXPECT_EQ(lob.best_bid_price, 100);

    lob.cancel_order('B', 100, 50);
    EXPECT_EQ(lob.bids[static_cast<std::size_t>(idx_best)].order_count, 0u);
    EXPECT_EQ(lob.bids[static_cast<std::size_t>(idx_best)].total_qty, 0);

    EXPECT_EQ(lob.best_bid_price, 99);
    EXPECT_GT(lob.bids[static_cast<std::size_t>(idx_second)].order_count, 0u);
}

TEST(PriceLadderTest, ReduceOrderQtyDoesNotChangeOrderCount) {
    LOB lob;
    lob.tick_size = 1;

    lob.add_order('B', 100, 50);
    lob.add_order('B', 100, 25);

    int idx = lob.price_to_index('B', 100);
    ASSERT_GE(idx, 0);

    auto& level = lob.bids[static_cast<std::size_t>(idx)];
    EXPECT_EQ(level.total_qty, 75);
    EXPECT_EQ(level.order_count, 2u);

    lob.reduce_order_qty('B', 100, 10);
    EXPECT_EQ(level.total_qty, 65);
    EXPECT_EQ(level.order_count, 2u);
}

