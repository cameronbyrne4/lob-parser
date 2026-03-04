#include <array>
#include <cstddef>

#include <gtest/gtest.h>

#include "itch/decoder.hpp"

using namespace itch;

TEST(DecoderTest, AddOrderDecodesPriceAndShares) {
    std::array<std::byte, 36> buf{};

    buf[0] = std::byte{'A'};
    buf[1] = std::byte{0x01};
    buf[2] = std::byte{0x02};
    buf[3] = std::byte{0x00};
    buf[4] = std::byte{0x01};
    buf[5] = std::byte{0x00};
    buf[6] = std::byte{0x00};
    buf[7] = std::byte{0x00};
    buf[8] = std::byte{0x00};
    buf[9] = std::byte{0x00};
    buf[10] = std::byte{0x01};

    buf[11] = std::byte{0x00};
    buf[12] = std::byte{0x00};
    buf[13] = std::byte{0x00};
    buf[14] = std::byte{0x00};
    buf[15] = std::byte{0x00};
    buf[16] = std::byte{0x00};
    buf[17] = std::byte{0x00};
    buf[18] = std::byte{0x2A};

    buf[19] = std::byte{'B'};

    buf[20] = std::byte{0x00};
    buf[21] = std::byte{0x00};
    buf[22] = std::byte{0x27};
    buf[23] = std::byte{0x10};

    const char symbol[8] = {'A','A','P','L',' ',' ',' ',' '};
    for (int i = 0; i < 8; ++i) {
        buf[24 + i] = std::byte{static_cast<unsigned char>(symbol[i])};
    }

    buf[32] = std::byte{0x00};
    buf[33] = std::byte{0x00};
    buf[34] = std::byte{0x27};
    buf[35] = std::byte{0x10};

    auto msg = decode_add_order(buf);

    EXPECT_EQ(msg.stock_locate, 0x0102);
    EXPECT_EQ(msg.tracking_number, 0x0001);
    EXPECT_EQ(msg.timestamp, 1u);
    EXPECT_EQ(msg.order_ref_number, 42u);
    EXPECT_EQ(msg.buy_sell_indicator, 'B');
    EXPECT_EQ(msg.shares, 10000u);
    EXPECT_EQ(msg.price, 10000u);
    EXPECT_EQ(std::string_view(msg.stock, 4), "AAPL");
}

TEST(DecoderTest, AddOrderShortBufferReturnsDefault) {
    std::array<std::byte, 10> buf{};
    auto msg = decode_add_order(buf);
    EXPECT_EQ(msg.shares, 0u);
    EXPECT_EQ(msg.price, 0u);
    EXPECT_EQ(msg.order_ref_number, 0u);
}

TEST(DecoderTest, SystemEventDecodesFields) {
    std::array<std::byte, 12> buf{};

    buf[0] = std::byte{'S'};
    buf[1] = std::byte{0x12};
    buf[2] = std::byte{0x34};
    buf[3] = std::byte{0xAB};
    buf[4] = std::byte{0xCD};

    buf[5] = std::byte{0x00};
    buf[6] = std::byte{0x00};
    buf[7] = std::byte{0x00};
    buf[8] = std::byte{0x00};
    buf[9] = std::byte{0x00};
    buf[10] = std::byte{0x02};

    buf[11] = std::byte{'O'};

    auto msg = decode_system_event(buf);

    EXPECT_EQ(msg.stock_locate, 0x1234);
    EXPECT_EQ(msg.tracking_number, 0xABCD);
    EXPECT_EQ(msg.timestamp, 2u);
    EXPECT_EQ(msg.event_code, 'O');
}

TEST(DecoderTest, AddOrderMpidDecodesAttribution) {
    std::array<std::byte, 40> buf{};
    buf[0] = std::byte{'F'};
    buf[1] = std::byte{0x00};
    buf[2] = std::byte{0x01};
    buf[3] = std::byte{0x00};
    buf[4] = std::byte{0x02};
    buf[5] = std::byte{0x00};
    buf[6] = std::byte{0x00};
    buf[7] = std::byte{0x00};
    buf[8] = std::byte{0x00};
    buf[9] = std::byte{0x00};
    buf[10] = std::byte{0x03};
    buf[11] = std::byte{0x00};
    buf[12] = std::byte{0x00};
    buf[13] = std::byte{0x00};
    buf[14] = std::byte{0x00};
    buf[15] = std::byte{0x00};
    buf[16] = std::byte{0x00};
    buf[17] = std::byte{0x00};
    buf[18] = std::byte{0x2A};
    buf[19] = std::byte{'S'};
    buf[20] = std::byte{0x00};
    buf[21] = std::byte{0x00};
    buf[22] = std::byte{0x00};
    buf[23] = std::byte{0x64};
    const char symbol[8] = {'M','S','F','T',' ',' ',' ',' '};
    for (int i = 0; i < 8; ++i) {
        buf[24 + i] = std::byte{static_cast<unsigned char>(symbol[i])};
    }
    buf[32] = std::byte{0x00};
    buf[33] = std::byte{0x00};
    buf[34] = std::byte{0x13};
    buf[35] = std::byte{0x88}; // 5000
    buf[36] = std::byte{'N'};
    buf[37] = std::byte{'S'};
    buf[38] = std::byte{'D'};
    buf[39] = std::byte{'Q'};

    auto msg = decode_add_order_mpid(buf);
    EXPECT_EQ(msg.stock_locate, 1u);
    EXPECT_EQ(msg.tracking_number, 2u);
    EXPECT_EQ(msg.timestamp, 3u);
    EXPECT_EQ(msg.order_ref_number, 42u);
    EXPECT_EQ(msg.buy_sell_indicator, 'S');
    EXPECT_EQ(msg.shares, 100u);
    EXPECT_EQ(msg.price, 5000u);
    EXPECT_EQ(std::string_view(msg.stock, 4), "MSFT");
    EXPECT_EQ(std::string_view(msg.attribution, 4), "NSDQ");
}

TEST(DecoderTest, OrderExecutedDecodesCoreFields) {
    std::array<std::byte, 31> buf{};
    buf[0] = std::byte{'E'};
    buf[1] = std::byte{0x00};
    buf[2] = std::byte{0x01};
    buf[3] = std::byte{0x00};
    buf[4] = std::byte{0x02};
    buf[5] = std::byte{0x00};
    buf[6] = std::byte{0x00};
    buf[7] = std::byte{0x00};
    buf[8] = std::byte{0x00};
    buf[9] = std::byte{0x00};
    buf[10] = std::byte{0x04};
    buf[11] = std::byte{0x00};
    buf[12] = std::byte{0x00};
    buf[13] = std::byte{0x00};
    buf[14] = std::byte{0x00};
    buf[15] = std::byte{0x00};
    buf[16] = std::byte{0x00};
    buf[17] = std::byte{0x00};
    buf[18] = std::byte{0x2A};
    buf[19] = std::byte{0x00};
    buf[20] = std::byte{0x00};
    buf[21] = std::byte{0x00};
    buf[22] = std::byte{0x64};
    buf[23] = std::byte{0x00};
    buf[24] = std::byte{0x00};
    buf[25] = std::byte{0x00};
    buf[26] = std::byte{0x00};
    buf[27] = std::byte{0x00};
    buf[28] = std::byte{0x00};
    buf[29] = std::byte{0x00};
    buf[30] = std::byte{0x05};

    auto msg = decode_order_executed(buf);
    EXPECT_EQ(msg.stock_locate, 1u);
    EXPECT_EQ(msg.tracking_number, 2u);
    EXPECT_EQ(msg.timestamp, 4u);
    EXPECT_EQ(msg.order_ref_number, 42u);
    EXPECT_EQ(msg.executed_shares, 100u);
    EXPECT_EQ(msg.match_number, 5u);
}

TEST(DecoderTest, TradeMessageDecodesFields) {
    std::array<std::byte, 44> buf{};
    buf[0] = std::byte{'P'};
    buf[1] = std::byte{0x00};
    buf[2] = std::byte{0x01};
    buf[3] = std::byte{0x00};
    buf[4] = std::byte{0x02};
    buf[5] = std::byte{0x00};
    buf[6] = std::byte{0x00};
    buf[7] = std::byte{0x00};
    buf[8] = std::byte{0x00};
    buf[9] = std::byte{0x00};
    buf[10] = std::byte{0x06};
    buf[11] = std::byte{0x00};
    buf[12] = std::byte{0x00};
    buf[13] = std::byte{0x00};
    buf[14] = std::byte{0x00};
    buf[15] = std::byte{0x00};
    buf[16] = std::byte{0x00};
    buf[17] = std::byte{0x00};
    buf[18] = std::byte{0x2A};
    buf[19] = std::byte{'B'};
    buf[20] = std::byte{0x00};
    buf[21] = std::byte{0x00};
    buf[22] = std::byte{0x00};
    buf[23] = std::byte{0x64};
    const char symbol2[8] = {'G','O','O','G',' ',' ',' ',' '};
    for (int i = 0; i < 8; ++i) {
        buf[24 + i] = std::byte{static_cast<unsigned char>(symbol2[i])};
    }
    buf[32] = std::byte{0x00};
    buf[33] = std::byte{0x00};
    buf[34] = std::byte{0x27};
    buf[35] = std::byte{0x10};
    buf[36] = std::byte{0x00};
    buf[37] = std::byte{0x00};
    buf[38] = std::byte{0x00};
    buf[39] = std::byte{0x00};
    buf[40] = std::byte{0x00};
    buf[41] = std::byte{0x00};
    buf[42] = std::byte{0x00};
    buf[43] = std::byte{0x07};

    auto msg = decode_trade(buf);
    EXPECT_EQ(msg.stock_locate, 1u);
    EXPECT_EQ(msg.tracking_number, 2u);
    EXPECT_EQ(msg.timestamp, 6u);
    EXPECT_EQ(msg.order_ref_number, 42u);
    EXPECT_EQ(msg.buy_sell_indicator, 'B');
    EXPECT_EQ(msg.shares, 100u);
    EXPECT_EQ(msg.price, 10000u);
    EXPECT_EQ(std::string_view(msg.stock, 4), "GOOG");
    EXPECT_EQ(msg.match_number, 7u);
}

TEST(DecoderTest, NoiiDecodesCoreFields) {
    std::array<std::byte, 50> buf{};
    buf[0] = std::byte{'I'};
    buf[1] = std::byte{0x00};
    buf[2] = std::byte{0x01};
    buf[3] = std::byte{0x00};
    buf[4] = std::byte{0x02};
    buf[5] = std::byte{0x00};
    buf[6] = std::byte{0x00};
    buf[7] = std::byte{0x00};
    buf[8] = std::byte{0x00};
    buf[9] = std::byte{0x00};
    buf[10] = std::byte{0x08};
    buf[11] = std::byte{0x00};
    buf[12] = std::byte{0x00};
    buf[13] = std::byte{0x00};
    buf[14] = std::byte{0x00};
    buf[15] = std::byte{0x00};
    buf[16] = std::byte{0x00};
    buf[17] = std::byte{0x00};
    buf[18] = std::byte{0x64};
    buf[19] = std::byte{0x00};
    buf[20] = std::byte{0x00};
    buf[21] = std::byte{0x00};
    buf[22] = std::byte{0x00};
    buf[23] = std::byte{0x00};
    buf[24] = std::byte{0x00};
    buf[25] = std::byte{0x00};
    buf[26] = std::byte{0x32};
    buf[27] = std::byte{'B'};
    const char symbol3[8] = {'A','A','P','L',' ',' ',' ',' '};
    for (int i = 0; i < 8; ++i) {
        buf[28 + i] = std::byte{static_cast<unsigned char>(symbol3[i])};
    }
    buf[36] = std::byte{0x00};
    buf[37] = std::byte{0x00};
    buf[38] = std::byte{0x27};
    buf[39] = std::byte{0x10};
    buf[40] = std::byte{0x00};
    buf[41] = std::byte{0x00};
    buf[42] = std::byte{0x13};
    buf[43] = std::byte{0x88};
    buf[44] = std::byte{0x00};
    buf[45] = std::byte{0x00};
    buf[46] = std::byte{0x09};
    buf[47] = std::byte{0xC4};
    buf[48] = std::byte{'O'};
    buf[49] = std::byte{'1'};

    auto msg = decode_noii(buf);
    EXPECT_EQ(msg.stock_locate, 1u);
    EXPECT_EQ(msg.tracking_number, 2u);
    EXPECT_EQ(msg.timestamp, 8u);
    EXPECT_EQ(msg.paired_shares, 100u);
    EXPECT_EQ(msg.imbalance_shares, 50u);
    EXPECT_EQ(msg.imbalance_direction, 'B');
    EXPECT_EQ(std::string_view(msg.stock, 4), "AAPL");
    EXPECT_EQ(msg.far_price, 10000u);
    EXPECT_EQ(msg.near_price, 5000u);
    EXPECT_EQ(msg.reference_price, 2500u);
    EXPECT_EQ(msg.cross_type, 'O');
    EXPECT_EQ(msg.price_variation_indicator, '1');
}


