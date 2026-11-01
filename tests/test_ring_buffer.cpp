#include <gtest/gtest.h>

#include <cstdint>
#include <thread>

#include "util/spsc_ring_buffer.hpp"

using util::SpscRingBuffer;

TEST(SpscRingBuffer, StartsEmpty) {
    SpscRingBuffer<int, 4> rb;
    EXPECT_TRUE(rb.empty());
    EXPECT_FALSE(rb.pop().has_value());
}

TEST(SpscRingBuffer, FifoOrder) {
    SpscRingBuffer<int, 4> rb;
    ASSERT_TRUE(rb.push(1));
    ASSERT_TRUE(rb.push(2));
    EXPECT_EQ(rb.pop(), 1);
    EXPECT_EQ(rb.pop(), 2);
}

TEST(SpscRingBuffer, AllSlotsUsableThenRejectsWhenFull) {
    SpscRingBuffer<int, 4> rb;
    for (int i = 0; i < 4; ++i) {
        ASSERT_TRUE(rb.push(i));
    }
    EXPECT_FALSE(rb.push(99));
    EXPECT_EQ(rb.size(), 4u);
}

TEST(SpscRingBuffer, WrapsAroundManyTimes) {
    SpscRingBuffer<int, 4> rb;
    for (int i = 0; i < 1000; ++i) {
        ASSERT_TRUE(rb.push(i));
        ASSERT_EQ(rb.pop(), i);
    }
}

TEST(SpscRingBuffer, CountersLiveOnSeparateCacheLines) {
    // head_ and tail_ are alignas(64): the object is at least 3 cache lines.
    EXPECT_GE(sizeof(SpscRingBuffer<std::uint8_t, 2>), 3u * 64u);
    EXPECT_EQ(alignof(SpscRingBuffer<std::uint8_t, 2>), 64u);
}

// One producer thread, one consumer thread. Every value must arrive exactly
// once and in order. Run under ThreadSanitizer in CI to catch data races.
TEST(SpscRingBuffer, ConcurrentProducerConsumerKeepsOrder) {
    constexpr std::uint32_t kCount = 200000;
    SpscRingBuffer<std::uint32_t, 256> rb;

    std::thread producer([&] {
        for (std::uint32_t i = 0; i < kCount; ++i) {
            while (!rb.push(i)) {
                std::this_thread::yield();
            }
        }
    });

    std::uint32_t expected = 0;
    while (expected < kCount) {
        if (auto v = rb.pop()) {
            ASSERT_EQ(*v, expected);
            ++expected;
        } else {
            std::this_thread::yield();
        }
    }
    producer.join();
    EXPECT_TRUE(rb.empty());
}
