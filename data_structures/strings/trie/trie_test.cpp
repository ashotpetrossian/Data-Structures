#include "data_structures/strings/trie/trie.hpp"

#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace {

using ds::strings::Trie;

TEST(TrieTest, InsertSearchAutocompleteAndSafePrefixPreservingRemoval) {
    Trie trie;
    EXPECT_TRUE(trie.insert("cat"));
    EXPECT_TRUE(trie.insert("car"));
    EXPECT_TRUE(trie.insert("card"));
    EXPECT_TRUE(trie.insert("dog"));
    EXPECT_FALSE(trie.insert("car")); // duplicate ignored

    EXPECT_EQ(trie.size(), 4U);
    EXPECT_TRUE(trie.contains("card"));
    EXPECT_FALSE(trie.contains("ca"));
    EXPECT_TRUE(trie.starts_with("ca"));
    EXPECT_FALSE(trie.starts_with("zz"));
    EXPECT_EQ(trie.count_words_with_prefix("ca"), 3U);
    EXPECT_EQ(trie.autocomplete("ca"), (std::vector<std::string>{"car", "card", "cat"}));

    // Regression: removing "card" MUST NOT destroy prefix word "car" or root!
    EXPECT_TRUE(trie.remove("card"));
    EXPECT_FALSE(trie.contains("card"));
    EXPECT_TRUE(trie.contains("car"));
    EXPECT_TRUE(trie.contains("cat"));
    EXPECT_EQ(trie.count_words_with_prefix("ca"), 2U);

    // Removing prefix word "car" preserves "cat"
    EXPECT_TRUE(trie.remove("car"));
    EXPECT_FALSE(trie.contains("car"));
    EXPECT_TRUE(trie.contains("cat"));

    // Removing missing word returns false without mutating trie
    EXPECT_FALSE(trie.remove("cab"));
    EXPECT_FALSE(trie.remove("missing"));
    EXPECT_EQ(trie.size(), 2U);

    // Draining all words leaves root valid and reusable (old bug deleted root!)
    EXPECT_TRUE(trie.remove("cat"));
    EXPECT_TRUE(trie.remove("dog"));
    EXPECT_TRUE(trie.empty());
    EXPECT_FALSE(trie.starts_with("c"));
    EXPECT_TRUE(trie.insert("reborn"));
    EXPECT_TRUE(trie.contains("reborn"));
}

TEST(TrieTest, EmptyStringConsistencyAndCopyMoveSemantics) {
    Trie t;
    EXPECT_FALSE(t.contains(""));
    EXPECT_FALSE(t.starts_with(""));
    EXPECT_TRUE(t.insert(""));
    EXPECT_TRUE(t.contains(""));
    EXPECT_TRUE(t.starts_with(""));
    EXPECT_EQ(t.count_words_with_prefix(""), 1U);
    EXPECT_EQ(t.autocomplete(""), (std::vector<std::string>{""}));
    EXPECT_TRUE(t.remove(""));
    EXPECT_FALSE(t.contains(""));

    t.insert("alpha");
    t.insert("beta");
    Trie copy(t);
    EXPECT_TRUE(copy.remove("alpha"));
    EXPECT_TRUE(t.contains("alpha"));
    EXPECT_FALSE(copy.contains("alpha"));

    Trie moved(std::move(t));
    EXPECT_TRUE(t.empty());
    EXPECT_FALSE(t.contains("alpha"));
    EXPECT_TRUE(t.insert("fresh")); // moved-from object remains valid
    EXPECT_EQ(moved.size(), 2U);

    // Copy/move assignment + clear()
    Trie assigned;
    assigned = moved;
    EXPECT_EQ(assigned.autocomplete(""), (std::vector<std::string>{"alpha", "beta"}));
    assigned.clear();
    EXPECT_TRUE(assigned.empty());
    assigned = std::move(moved);
    EXPECT_EQ(assigned.size(), 2U);
    EXPECT_TRUE(moved.empty());
}

TEST(TrieTest, UnsignedByteOrderingAndDeepIterativeWordSafety) {
    Trie bytes;
    bytes.insert(std::string(1, static_cast<char>(0xFF)));
    bytes.insert(std::string(1, static_cast<char>(0x7F)));
    bytes.insert(std::string(1, static_cast<char>(0x80)));
    const std::vector<std::string> expected = {
        std::string(1, static_cast<char>(0x7F)),
        std::string(1, static_cast<char>(0x80)),
        std::string(1, static_cast<char>(0xFF)),
    };
    EXPECT_EQ(bytes.autocomplete(""), expected);

    // Deep 2,000-char word verifies iterative autocomplete, clone, and destructor
    Trie deep;
    const std::string long_word(2000, 'a');
    EXPECT_TRUE(deep.insert(long_word));
    EXPECT_TRUE(deep.contains(long_word));
    EXPECT_EQ(deep.autocomplete(long_word.substr(0, 10)), (std::vector<std::string>{long_word}));
    Trie deep_copy(deep);
    EXPECT_TRUE(deep_copy.contains(long_word));
}

} // namespace
