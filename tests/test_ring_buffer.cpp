#include "eoir/common/ring_buffer.hpp"

#include <thread>
#include <vector>

#include <gtest/gtest.h>

using eoir::RingBuffer;

TEST(RingBufferTest, PushPop) {
    RingBuffer<int, 4> rb;
    EXPECT_TRUE(rb.empty());
    EXPECT_EQ(rb.size(), 0u);

    EXPECT_TRUE(rb.try_push(42));
    EXPECT_FALSE(rb.empty());
    EXPECT_EQ(rb.size(), 1u);

    auto val = rb.try_pop();
    ASSERT_TRUE(val.has_value());
    EXPECT_EQ(*val, 42);
    EXPECT_TRUE(rb.empty());
}

TEST(RingBufferTest, Full) {
    RingBuffer<int, 3> rb;
    EXPECT_TRUE(rb.try_push(1));
    EXPECT_TRUE(rb.try_push(2));
    EXPECT_TRUE(rb.try_push(3));
    EXPECT_TRUE(rb.full());
    EXPECT_FALSE(rb.try_push(4));  // Buffer is full

    auto val = rb.try_pop();
    ASSERT_TRUE(val.has_value());
    EXPECT_EQ(*val, 1);
    EXPECT_FALSE(rb.full());
}

TEST(RingBufferTest, EmptyPop) {
    RingBuffer<int, 4> rb;
    auto val = rb.try_pop();
    EXPECT_FALSE(val.has_value());
}

TEST(RingBufferTest, FIFO) {
    RingBuffer<int, 8> rb;
    for (int i = 0; i < 5; ++i) {
        EXPECT_TRUE(rb.try_push(i));
    }
    for (int i = 0; i < 5; ++i) {
        auto val = rb.try_pop();
        ASSERT_TRUE(val.has_value());
        EXPECT_EQ(*val, i);
    }
}

TEST(RingBufferTest, WrapAround) {
    RingBuffer<int, 4> rb;
    // Fill and drain several times to test wrap-around
    for (int round = 0; round < 5; ++round) {
        for (int i = 0; i < 4; ++i) {
            EXPECT_TRUE(rb.try_push(round * 10 + i));
        }
        for (int i = 0; i < 4; ++i) {
            auto val = rb.try_pop();
            ASSERT_TRUE(val.has_value());
            EXPECT_EQ(*val, round * 10 + i);
        }
    }
}

TEST(RingBufferTest, MultithreadedStress) {
    constexpr int NUM_ITEMS = 100000;
    RingBuffer<int, 1024> rb;
    std::vector<int> received;
    received.reserve(NUM_ITEMS);

    std::thread producer([&]() {
        for (int i = 0; i < NUM_ITEMS; ++i) {
            while (!rb.try_push(i)) {
                std::this_thread::yield();
            }
        }
    });

    std::thread consumer([&]() {
        int count = 0;
        while (count < NUM_ITEMS) {
            auto val = rb.try_pop();
            if (val.has_value()) {
                received.push_back(*val);
                ++count;
            } else {
                std::this_thread::yield();
            }
        }
    });

    producer.join();
    consumer.join();

    ASSERT_EQ(received.size(), static_cast<std::size_t>(NUM_ITEMS));
    for (int i = 0; i < NUM_ITEMS; ++i) {
        EXPECT_EQ(received[static_cast<std::size_t>(i)], i);
    }
}

TEST(RingBufferTest, MoveSemantics) {
    RingBuffer<std::vector<int>, 4> rb;
    std::vector<int> data = {1, 2, 3, 4, 5};
    EXPECT_TRUE(rb.try_push(std::move(data)));
    EXPECT_TRUE(data.empty());  // Moved from

    auto val = rb.try_pop();
    ASSERT_TRUE(val.has_value());
    EXPECT_EQ(val->size(), 5u);
    EXPECT_EQ((*val)[0], 1);
}
