#include "data_structures/sequences/ring_buffer/ring_buffer.hpp"

#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using ds::sequences::RingBuffer;

struct Tracked {
    static inline int alive = 0;
    int value;
    explicit Tracked(int v) : value(v) { ++alive; } // NOT default-constructible!
    Tracked(const Tracked& o) : value(o.value) { ++alive; }
    Tracked(Tracked&& o) noexcept : value(o.value) { ++alive; }
    Tracked& operator=(const Tracked&) = default;
    Tracked& operator=(Tracked&&) noexcept = default;
    ~Tracked() { --alive; }
};

TEST(RingBufferTest, WrapAroundResizeAndImmediateDestruction) {
    Tracked::alive = 0;
    {
        RingBuffer<Tracked> rb(4);
        rb.emplace_back(1);
        rb.emplace_back(2);
        rb.emplace_back(3);
        EXPECT_EQ(Tracked::alive, 3);

        rb.pop_front(); // immediately destroys Tracked(1)!
        EXPECT_EQ(Tracked::alive, 2);

        // Wrap around indices 3 -> 0 -> 1, then trigger growth from cap 4 -> 8
        rb.emplace_back(4);
        rb.emplace_back(5);
        EXPECT_EQ(rb.capacity(), 4U);
        rb.emplace_back(6); // reallocates and linearizes [2,3,4,5,6]
        EXPECT_EQ(rb.capacity(), 8U);
        EXPECT_EQ(Tracked::alive, 5);

        rb.emplace_front(1);
        EXPECT_EQ(rb.front().value, 1);
        EXPECT_EQ(rb.back().value, 6);
        EXPECT_EQ(rb.at(2).value, 3);

        rb.pop_back();
        EXPECT_EQ(Tracked::alive, 5);
        rb.clear();
        EXPECT_EQ(Tracked::alive, 0);
    }
    EXPECT_EQ(Tracked::alive, 0);
}

TEST(RingBufferTest, RuleOfFiveMovedFromSafetyAndValidation) {
    RingBuffer<std::string> a;
    a.push_back("b");
    a.push_front("a");
    a.push_back("c");
    EXPECT_EQ(a.to_vector(), (std::vector<std::string>{"a", "b", "c"}));

    RingBuffer<std::string> copy(a);
    copy.pop_front();
    EXPECT_EQ(a.size(), 3U);
    EXPECT_EQ(copy.to_vector(), (std::vector<std::string>{"b", "c"}));

    // Regression: moved-from RingBuffer must be empty & safe (no null deref!)
    RingBuffer<std::string> moved(std::move(a));
    EXPECT_TRUE(a.empty());
    EXPECT_EQ(a.capacity(), 0U);
    EXPECT_THROW((void)a.front(), std::out_of_range);
    a.push_back("reused");
    EXPECT_EQ(a.front(), "reused");
    EXPECT_EQ(moved.to_vector(), (std::vector<std::string>{"a", "b", "c"}));

    // Validation
    RingBuffer<int> empty;
    EXPECT_THROW(empty.pop_front(), std::out_of_range);
    EXPECT_THROW(empty.pop_back(), std::out_of_range);
    EXPECT_THROW((void)empty.back(), std::out_of_range);
    EXPECT_THROW((void)empty.at(0), std::out_of_range);

    // Copy and move assignment
    RingBuffer<std::string> assigned;
    assigned = moved;
    EXPECT_EQ(assigned.to_vector(), (std::vector<std::string>{"a", "b", "c"}));
    RingBuffer<std::string> move_assigned;
    move_assigned = std::move(assigned);
    EXPECT_TRUE(assigned.empty());
    EXPECT_EQ(move_assigned.to_vector(), (std::vector<std::string>{"a", "b", "c"}));
}

TEST(RingBufferTest, SelfAliasingGrowthAndPushFrontWrapResize) {
    // Regression: pushing a reference to an element inside the same buffer while full
    // must construct the new element before freeing the old buffer (no heap-use-after-free!).
    RingBuffer<std::string> rb(4);
    rb.push_back("first_long_string_to_defeat_sso_0001");
    rb.push_back("second_long_string_to_defeat_sso_002");
    rb.push_back("third_long_string_to_defeat_sso_0003");
    rb.push_back("fourth_long_string_to_defeat_sso_004");
    EXPECT_EQ(rb.size(), rb.capacity());

    rb.push_back(rb.front()); // triggers growth 4 -> 8 while aliasing front()!
    EXPECT_EQ(rb.back(), "first_long_string_to_defeat_sso_0001");
    EXPECT_EQ(rb.size(), 5U);

    // Fill back up to capacity 8 and alias back() on push_front() growth 8 -> 16!
    rb.push_back("fifth");
    rb.push_back("sixth");
    rb.push_back("seventh_long_string_to_defeat_sso_07");
    EXPECT_EQ(rb.size(), rb.capacity());
    rb.push_front(rb.back());
    EXPECT_EQ(rb.front(), "seventh_long_string_to_defeat_sso_07");
    EXPECT_EQ(rb.size(), 9U);

    // Push-front wrap-around followed by resize preserves exact logical order
    RingBuffer<int> wrapped(4);
    wrapped.push_back(3);
    wrapped.push_back(4);
    wrapped.push_front(2);
    wrapped.push_front(1);
    EXPECT_EQ(wrapped.size(), wrapped.capacity());
    wrapped.push_front(0); // growth during wrapped push_front
    EXPECT_EQ(wrapped.to_vector(), (std::vector<int>{0, 1, 2, 3, 4}));
}

} // namespace
