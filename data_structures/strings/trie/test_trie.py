import unittest
from trie import Trie


class TestTrie(unittest.TestCase):
    def test_insert_autocomplete_and_safe_removal(self) -> None:
        trie = Trie()
        for w in ("cat", "car", "card", "dog"):
            self.assertTrue(trie.insert(w))
        self.assertFalse(trie.insert("car"))
        self.assertEqual(len(trie), 4)
        self.assertTrue("card" in trie)
        self.assertFalse("ca" in trie)
        self.assertTrue(trie.starts_with("ca"))
        self.assertEqual(trie.count_words_with_prefix("ca"), 3)
        self.assertEqual(trie.autocomplete("ca"), ["car", "card", "cat"])

        # Removing "card" must preserve prefix word "car"
        self.assertTrue(trie.remove("card"))
        self.assertFalse(trie.contains("card"))
        self.assertTrue(trie.contains("car"))
        self.assertTrue(trie.contains("cat"))
        self.assertFalse(trie.remove("missing"))

        # Drain completely and reuse
        for w in ("car", "cat", "dog"):
            self.assertTrue(trie.remove(w))
        self.assertTrue(trie.empty)
        self.assertFalse(trie.starts_with("c"))
        self.assertTrue(trie.insert("reborn"))
        self.assertTrue(trie.contains("reborn"))

    def test_empty_string_consistency(self) -> None:
        trie = Trie()
        self.assertFalse(trie.contains(""))
        self.assertFalse(trie.starts_with(""))
        self.assertTrue(trie.insert(""))
        self.assertTrue(trie.contains(""))
        self.assertTrue(trie.starts_with(""))
        self.assertEqual(trie.autocomplete(""), [""])
        self.assertTrue(trie.remove(""))
        self.assertFalse(trie.contains(""))
        trie.clear()
        self.assertTrue(trie.empty)

    def test_deep_word_iterative_autocomplete(self) -> None:
        trie = Trie()
        long_word = "a" * 2000
        self.assertTrue(trie.insert(long_word))
        self.assertTrue(trie.contains(long_word))
        self.assertEqual(trie.autocomplete("a" * 10), [long_word])


if __name__ == "__main__":
    unittest.main()
