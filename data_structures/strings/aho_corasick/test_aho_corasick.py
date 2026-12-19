import unittest
from aho_corasick import AhoCorasick, AhoMatch


class TestAhoCorasick(unittest.TestCase):
    def test_classic_ushers_overlapping_matches(self) -> None:
        ac = AhoCorasick(["he", "she", "his", "hers"])
        matches = ac.search("ushers")
        self.assertEqual(
            matches,
            [
                AhoMatch(pattern_id=1, start=1, end=4),
                AhoMatch(pattern_id=0, start=2, end=4),
                AhoMatch(pattern_id=3, start=2, end=6),
            ],
        )
        self.assertTrue(ac.contains_any("ushers"))
        self.assertFalse(ac.contains_any("xyz"))

    def test_incremental_rebuild_and_duplicates(self) -> None:
        ac = AhoCorasick()
        self.assertEqual(ac.add_pattern("aba"), 0)
        self.assertEqual(ac.add_pattern("aba"), 1)
        self.assertEqual(ac.add_pattern("ba"), 2)
        self.assertEqual(len(ac.search("ababa")), 6)

        ac.add_pattern("baba")
        self.assertEqual(len(ac.search("ababa")), 7)
        self.assertEqual(ac.pattern(3), "baba")

    def test_empty_and_validation(self) -> None:
        ac = AhoCorasick()
        self.assertEqual(ac.search("abc"), [])
        self.assertFalse(ac.contains_any("abc"))
        with self.assertRaises(ValueError):
            ac.add_pattern("")
        with self.assertRaises(IndexError):
            ac.pattern(0)


if __name__ == "__main__":
    unittest.main()
