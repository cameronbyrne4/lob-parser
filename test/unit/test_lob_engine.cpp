#include <array>
#include <cstddef>

#include <gtest/gtest.h>

#include "itch/lob_engine.hpp"

using namespace itch;

// Helper to craft a simple Add Order ('A') message buffer.
static std::array<std::byte, 36> make_add_order(char side, std::uint64_t order_ref,
                                                std::uint32_t shares,
                                                std::uint32_t price_ticks) {
    std::array<std::byte, 36> buf{};
    buf[0] = std::byte{'A'};
    // Stock locate = 1
    buf[1] = std::byte{0x00};
    buf[2] = std::byte{0x01};
    // Tracking number = 1
    buf[3] = std::byte{0x00};
    buf[4] = std::byte{0x01};
    // Timestamp = 1 (6 bytes)
    buf[5] = std::byte{0x00};
    buf[6] = std::byte{0x00};
    buf[7] = std::byte{0x00};
    buf[8] = std::byte{0x00};
    buf[9] = std::byte{0x00};
    buf[10] = std::byte{0x01};
    // Order ref (8 bytes)
    buf[11] = std::byte{0x00};
    buf[12] = std::byte{0x00};
    buf[13] = std::byte{0x00};
    buf[14] = std::byte{0x00};
    buf[15] = std::byte{0x00};
    buf[16] = std::byte{0x00};
    buf[17] = std::byte{static_cast<unsigned char>((order_ref >> 8) & 0xFF)};
    buf[18] = std::byte{static_cast<unsigned char>(order_ref & 0xFF)};
    // Side
    buf[19] = std::byte{static_cast<unsigned char>(side)};
    // Shares (4 bytes)
    buf[20] = std::byte{static_cast<unsigned char>((shares >> 24) & 0xFF)};
    buf[21] = std::byte{static_cast<unsigned char>((shares >> 16) & 0xFF)};
    buf[22] = std::byte{static_cast<unsigned char>((shares >> 8) & 0xFF)};
    buf[23] = std::byte{static_cast<unsigned char>(shares & 0xFF)};
    // Stock = \"TEST    \"
    const char symbol[8] = {'T', 'E', 'S', 'T', ' ', ' ', ' ', ' '};
    for (int i = 0; i < 8; ++i) {
        buf[24 + i] = std::byte{static_cast<unsigned char>(symbol[i])};
    }
    // Price (4 bytes)
    buf[32] = std::byte{static_cast<unsigned char>((price_ticks >> 24) & 0xFF)};
    buf[33] = std::byte{static_cast<unsigned char>((price_ticks >> 16) & 0xFF)};
    buf[34] = std::byte{static_cast<unsigned char>((price_ticks >> 8) & 0xFF)};
    buf[35] = std::byte{static_cast<unsigned char>(price_ticks & 0xFF)};
    return buf;
}

// Helper to craft an Order Executed ('E') message buffer.
static std::array<std::byte, 31> make_order_executed(std::uint64_t order_ref,
                                                     std::uint32_t executed_shares) {
    std::array<std::byte, 31> buf{};
    buf[0] = std::byte{'E'};
    // Stock locate = 1
    buf[1] = std::byte{0x00};
    buf[2] = std::byte{0x01};
    // Tracking number = 1
    buf[3] = std::byte{0x00};
    buf[4] = std::byte{0x01};
    // Timestamp = 1 (6 bytes)
    buf[5]  = std::byte{0x00};
    buf[6]  = std::byte{0x00};
    buf[7]  = std::byte{0x00};
    buf[8]  = std::byte{0x00};
    buf[9]  = std::byte{0x00};
    buf[10] = std::byte{0x01};
    // Order ref (8 bytes) - keep consistent with make_add_order (low 16 set)
    buf[11] = std::byte{0x00};
    buf[12] = std::byte{0x00};
    buf[13] = std::byte{0x00};
    buf[14] = std::byte{0x00};
    buf[15] = std::byte{0x00};
    buf[16] = std::byte{0x00};
    buf[17] = std::byte{static_cast<unsigned char>((order_ref >> 8) & 0xFF)};
    buf[18] = std::byte{static_cast<unsigned char>(order_ref & 0xFF)};
    // Executed shares (4 bytes)
    buf[19] = std::byte{static_cast<unsigned char>((executed_shares >> 24) & 0xFF)};
    buf[20] = std::byte{static_cast<unsigned char>((executed_shares >> 16) & 0xFF)};
    buf[21] = std::byte{static_cast<unsigned char>((executed_shares >> 8) & 0xFF)};
    buf[22] = std::byte{static_cast<unsigned char>(executed_shares & 0xFF)};
    // Match number = 1
    buf[23] = std::byte{0x00};
    buf[24] = std::byte{0x00};
    buf[25] = std::byte{0x00};
    buf[26] = std::byte{0x00};
    buf[27] = std::byte{0x00};
    buf[28] = std::byte{0x00};
    buf[29] = std::byte{0x00};
    buf[30] = std::byte{0x01};
    return buf;
}

TEST(LOBEngineTest, AddOrderUpdatesBook) {
    using TestEngine = LOBEngine<(1u << 12)>;
    TestEngine engine;
    auto buf = make_add_order('B', 42, 100, 10000);
    engine.process_message(buf);

    const LOB& lob = engine.lob();
    EXPECT_EQ(lob.best_bid_price, 10000);

    int idx = lob.price_to_index('B', 10000);
    ASSERT_GE(idx, 0);
    const auto& level = lob.bids[static_cast<std::size_t>(idx)];
    EXPECT_EQ(level.total_qty, 100);
    EXPECT_EQ(level.order_count, 1u);
}

TEST(LOBEngineTest, PartialExecuteReducesQtyButKeepsOrderCount) {
    using TestEngine = LOBEngine<(1u << 12)>;
    TestEngine engine;

    engine.process_message(make_add_order('B', 42, 100, 10000));
    engine.process_message(make_order_executed(42, 40));

    const LOB& lob = engine.lob();
    int idx = lob.price_to_index('B', 10000);
    ASSERT_GE(idx, 0);
    const auto& level = lob.bids[static_cast<std::size_t>(idx)];
    EXPECT_EQ(level.total_qty, 60);
    EXPECT_EQ(level.order_count, 1u);
}

