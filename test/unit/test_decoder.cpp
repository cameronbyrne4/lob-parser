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


