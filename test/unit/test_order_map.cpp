#include <gtest/gtest.h>

#include "itch/order_map.hpp"

using namespace itch;

TEST(OrderMapTest, InsertAndFind) {
    OrderMap<64> map;
    OrderEntry e{100, 5000, 50, 'B'};
    ASSERT_TRUE(map.insert(e));
    OrderEntry* p = map.find(100);
    ASSERT_NE(p, nullptr);
    EXPECT_EQ(p->order_ref, 100u);
    EXPECT_EQ(p->price, 5000);
    EXPECT_EQ(p->qty, 50u);
    EXPECT_EQ(p->side, 'B');
    EXPECT_EQ(map.size(), 1u);
}

TEST(OrderMapTest, FindMissingReturnsNull) {
    OrderMap<64> map;
    EXPECT_EQ(map.find(999), nullptr);
    OrderEntry e{100, 5000, 50, 'B'};
    map.insert(e);
    EXPECT_EQ(map.find(101), nullptr);
}

TEST(OrderMapTest, EraseRemovesEntry) {
    OrderMap<64> map;
    map.insert({100, 5000, 50, 'B'});
    ASSERT_NE(map.find(100), nullptr);
    EXPECT_TRUE(map.erase(100));
    EXPECT_EQ(map.find(100), nullptr);
    EXPECT_EQ(map.size(), 0u);
}

TEST(OrderMapTest, EraseMissingReturnsFalse) {
    OrderMap<64> map;
    map.insert({100, 5000, 50, 'B'});
    EXPECT_FALSE(map.erase(101));  // key not present
    EXPECT_TRUE(map.erase(100));   // remove the one we inserted
    EXPECT_FALSE(map.erase(100));   // already gone
}

TEST(OrderMapTest, InsertOverwritesSameKey) {
    OrderMap<64> map;
    map.insert({100, 5000, 50, 'B'});
    map.insert({100, 5100, 25, 'S'});
    OrderEntry* p = map.find(100);
    ASSERT_NE(p, nullptr);
    EXPECT_EQ(p->price, 5100);
    EXPECT_EQ(p->qty, 25u);
    EXPECT_EQ(p->side, 'S');
    EXPECT_EQ(map.size(), 1u);
}

TEST(OrderMapTest, MultipleInsertsAndFinds) {
    OrderMap<64> map;
    map.insert({1, 100, 10, 'B'});
    map.insert({2, 101, 20, 'S'});
    map.insert({3, 102, 30, 'B'});
    EXPECT_EQ(map.size(), 3u);
    EXPECT_EQ(map.find(1)->price, 100);
    EXPECT_EQ(map.find(2)->price, 101);
    EXPECT_EQ(map.find(3)->price, 102);
    map.erase(2);
    EXPECT_EQ(map.size(), 2u);
    EXPECT_EQ(map.find(2), nullptr);
    EXPECT_NE(map.find(1), nullptr);
    EXPECT_NE(map.find(3), nullptr);
}

TEST(OrderMapTest, ProbeCollisionsStillFindable) {
    // Use small capacity so we get collisions; keys that hash to same bucket
    OrderMap<8> map;
    // Insert several keys that may collide (e.g. 0, 8, 16 -> bucket 0)
    for (std::uint64_t i = 0; i < 6; ++i) {
        OrderEntry e{i, static_cast<std::int64_t>(i * 100), 10, 'B'};
        ASSERT_TRUE(map.insert(e)) << "insert failed at i=" << i;
    }
    for (std::uint64_t i = 0; i < 6; ++i) {
        const OrderEntry* p = map.find(i);
        ASSERT_NE(p, nullptr) << "find failed for i=" << i;
        EXPECT_EQ(p->price, static_cast<std::int64_t>(i * 100));
    }
}

TEST(OrderMapTest, EraseThenFindOthersInProbeChain) {
    OrderMap<8> map;
    map.insert({0, 0, 1, 'B'});
    map.insert({8, 8, 2, 'B'});   // same bucket as 0, probes forward
    map.insert({16, 16, 3, 'B'}); // same bucket, probes forward
    map.erase(0);
    EXPECT_EQ(map.find(0), nullptr);
    ASSERT_NE(map.find(8), nullptr);
    EXPECT_EQ(map.find(8)->qty, 2u);
    ASSERT_NE(map.find(16), nullptr);
    EXPECT_EQ(map.find(16)->qty, 3u);
}
