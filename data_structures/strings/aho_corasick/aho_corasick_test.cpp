#include "data_structures/strings/aho_corasick/aho_corasick.hpp"

#include <cstddef>
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using ds::strings::AhoCorasick;
using ds::strings::AhoMatch;

TEST(AhoCorasickTest, ClassicUshersOverlappingDictionaryLinks) {
    // Classic Aho-Corasick textbook example: {"he", "she", "his", "hers"} in "ushers"
    AhoCorasick ac({"he", "she", "his", "hers"});
    const auto matches = ac.search("ushers");

    // Matches at: "she" [1,4), "he" [2,4) via dict_link!, "hers" [2,6)
    const std::vector<AhoMatch> expected = {
        {1, 1, 4}, // "she"
        {0, 2, 4}, // "he"
        {3, 2, 6}, // "hers"
    };
    EXPECT_EQ(matches, expected);
    EXPECT_TRUE(ac.contains_any("ushers"));
    EXPECT_FALSE(ac.contains_any("xyz"));
}

TEST(AhoCorasickTest, IncrementalAddDuplicatesAndCopySafety) {
    AhoCorasick ac;
    const std::size_t id0 = ac.add_pattern("aba");
    const std::size_t id1 = ac.add_pattern("aba"); // duplicate tracked independently
    const std::size_t id2 = ac.add_pattern("ba");
    EXPECT_EQ(id0, 0U);
    EXPECT_EQ(id1, 1U);
    EXPECT_EQ(id2, 2U);

    // Auto-build triggered on search without explicit build()
    const auto m1 = ac.search("ababa");
    EXPECT_EQ(m1.size(), 6U); // two "aba" at [0,3), one "ba" at [1,3), two "aba" at [2,5), one "ba" at [3,5)

    // Incremental add_pattern after search automatically rebuilds failure links!
    ac.add_pattern("baba");
    const auto m2 = ac.search("ababa");
    EXPECT_EQ(m2.size(), 7U);

    // Value semantics: deep copy without double-free
    AhoCorasick copy(ac);
    EXPECT_EQ(copy.search("ababa"), m2);
    EXPECT_EQ(copy.pattern(3), "baba");
}

TEST(AhoCorasickTest, EmptyInputsAndValidation) {
    AhoCorasick ac;
    EXPECT_TRUE(ac.search("anything").empty());
    EXPECT_FALSE(ac.contains_any("anything"));
    EXPECT_THROW((void)ac.add_pattern(""), std::invalid_argument);
    EXPECT_THROW((void)ac.pattern(0), std::out_of_range);

    ac.add_pattern("abc");
    // Unbuilt const query must throw std::logic_error before build() is called
    const AhoCorasick& unbuilt_const = ac;
    EXPECT_THROW((void)unbuilt_const.search("abc"), std::logic_error);
    EXPECT_THROW((void)unbuilt_const.contains_any("abc"), std::logic_error);

    ac.build();
    EXPECT_TRUE(unbuilt_const.search("").empty());
    EXPECT_TRUE(unbuilt_const.contains_any("xxabc"));
    EXPECT_EQ(unbuilt_const.search("xxabc").size(), 1U);
}

TEST(AhoCorasickTest, DictionaryLinkSkipsNonOutputFailNode) {
    // At node "abc", fail points to "bc" (output), while for {"bc", "abcd", "xabcd"},
    // "xabc" -> fail("abc") -> non-output -> dict_link("bc") skips intermediate non-output nodes!
    AhoCorasick ac({"bc", "abcd", "xabcd"});
    const AhoCorasick& cac = ac;
    const auto matches = cac.search("xabc");
    const std::vector<AhoMatch> expected = {{0U, 2U, 4U}}; // "bc" at [2, 4)
    EXPECT_EQ(matches, expected);
    EXPECT_TRUE(cac.contains_any("xabc"));
}

} // namespace
