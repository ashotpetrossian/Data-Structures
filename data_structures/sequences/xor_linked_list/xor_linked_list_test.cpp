#include "data_structures/sequences/xor_linked_list/xor_linked_list.hpp"

#include <gtest/gtest.h>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using ds::sequences::XorLinkedList;

static_assert(std::bidirectional_iterator<XorLinkedList<int>::iterator>);
static_assert(std::bidirectional_iterator<XorLinkedList<int>::const_iterator>);

TEST(XorLinkedListTest, PushPopInsertEraseReverseAndBidirectionalIterators) {
    XorLinkedList<int> list;
    list.push_back(20);
    list.push_front(10);
    list.push_back(40);
    list.insert(2, 30);
    EXPECT_EQ(list.to_vector(), (std::vector<int>{10, 20, 30, 40}));
    EXPECT_EQ(list.front(), 10);
    EXPECT_EQ(list.back(), 40);

    // Reverse iteration via standard std::reverse_iterator
    const std::vector<int> rev(list.rbegin(), list.rend());
    EXPECT_EQ(rev, (std::vector<int>{40, 30, 20, 10}));

    // O(1) in-place reverse!
    list.reverse();
    EXPECT_EQ(list.to_vector(), (std::vector<int>{40, 30, 20, 10}));

    list.erase(1); // removes 30
    EXPECT_EQ(list.to_vector(), (std::vector<int>{40, 20, 10}));
    list.pop_front();
    list.pop_back();
    EXPECT_EQ(list.to_vector(), (std::vector<int>{20}));
    list.pop_front();
    EXPECT_TRUE(list.empty());
}

TEST(XorLinkedListTest, RuleOfFiveAndBoundsValidation) {
    XorLinkedList<std::string> a;
    a.push_back("alpha");
    a.push_back("beta");
    a.push_back("gamma");

    XorLinkedList<std::string> copy(a);
    copy.erase(1);
    EXPECT_EQ(a.to_vector(), (std::vector<std::string>{"alpha", "beta", "gamma"}));
    EXPECT_EQ(copy.to_vector(), (std::vector<std::string>{"alpha", "gamma"}));

    XorLinkedList<std::string> moved(std::move(a));
    EXPECT_TRUE(a.empty());
    a.push_back("fresh");
    EXPECT_EQ(a.front(), "fresh");
    EXPECT_EQ(moved.size(), 3U);

    XorLinkedList<int> empty;
    empty.reverse(); // no-op on empty
    EXPECT_TRUE(empty.empty());
    EXPECT_THROW(empty.pop_front(), std::out_of_range);
    EXPECT_THROW(empty.pop_back(), std::out_of_range);
    EXPECT_THROW((void)empty.front(), std::out_of_range);
    EXPECT_THROW((void)empty.back(), std::out_of_range);
    EXPECT_THROW(empty.insert(1, 5), std::out_of_range);
    EXPECT_THROW(empty.erase(0), std::out_of_range);

    // Single-element reverse & pop_back + const_iterator / crbegin traversal
    XorLinkedList<int> single;
    single.push_back(42);
    single.reverse();
    EXPECT_EQ(single.front(), 42);
    EXPECT_EQ(single.back(), 42);
    single.pop_back();
    EXPECT_TRUE(single.empty());

    XorLinkedList<int> nums;
    for (int v : {1, 2, 3, 4}) nums.push_back(v);
    const XorLinkedList<int>& cnums = nums;
    EXPECT_EQ(std::vector<int>(cnums.cbegin(), cnums.cend()), (std::vector<int>{1, 2, 3, 4}));
    EXPECT_EQ(std::vector<int>(cnums.rbegin(), cnums.rend()), (std::vector<int>{4, 3, 2, 1}));
}

} // namespace
