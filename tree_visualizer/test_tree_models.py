import random
import unittest
from presets import get_presets, make_random_preset
from tree_models import RecordedAVL, RecordedBTree, RecordedRB, run_sequence


class TestTreeModels(unittest.TestCase):
    def test_all_presets_preserve_invariants_across_all_three_trees(self) -> None:
        for name, ops in get_presets().items():
            results = run_sequence(ops)
            self.assertEqual(set(results.keys()), {"AVL", "RB", "BTree"}, msg=name)
            for kind, steps in results.items():
                self.assertEqual(len(steps), len(ops) + 1, msg=f"{name}/{kind}")
                for step in steps:
                    self.assertTrue(step.invariant_ok, msg=f"{name}/{kind} failed at {step.op_label}")

    def test_ascending_stress_triggers_rotations_recolors_and_splits(self) -> None:
        ops = get_presets()["Ascending Stress (1..15)"]
        res = run_sequence(ops)
        self.assertGreater(res["AVL"][-1].rotations, 0)
        self.assertGreater(res["RB"][-1].rotations, 0)
        self.assertGreater(res["RB"][-1].recolors, 0)
        self.assertGreater(res["BTree"][-1].splits_or_merges, 0)
        self.assertEqual(res["AVL"][-1].node_count, 15)
        self.assertEqual(res["RB"][-1].node_count, 15)
        self.assertEqual(res["BTree"][-1].node_count, 15)

    def test_randomized_300_op_oracle_key_set_parity(self) -> None:
        rng = random.Random(2026)
        avl, rb, bt = RecordedAVL(), RecordedRB(), RecordedBTree(2)
        oracle: set[int] = set()
        for _ in range(300):
            key = rng.randint(-40, 40)
            action = rng.choice(["insert", "insert", "delete", "search"])
            if action == "insert":
                expected = key not in oracle
                oracle.add(key)
                self.assertEqual(avl.insert(key), expected)
                self.assertEqual(rb.insert(key), expected)
                self.assertEqual(bt.insert(key), expected)
            elif action == "delete":
                expected = key in oracle
                oracle.discard(key)
                self.assertEqual(avl.delete(key), expected)
                self.assertEqual(rb.delete(key), expected)
                self.assertEqual(bt.delete(key), expected)
            else:
                expected = key in oracle
                self.assertEqual(avl.search(key), expected)
                self.assertEqual(rb.search(key), expected)
                self.assertEqual(bt.search(key), expected)
            sorted_oracle = sorted(oracle)
            self.assertEqual(avl.inorder(), sorted_oracle)
            self.assertEqual(rb.inorder(), sorted_oracle)
            self.assertEqual(bt.inorder(), sorted_oracle)
            self.assertTrue(avl.steps[-1].invariant_ok)
            self.assertTrue(rb.steps[-1].invariant_ok)
            self.assertTrue(bt.steps[-1].invariant_ok)

    def test_validation_duplicates_and_random_preset(self) -> None:
        avl, rb, bt = RecordedAVL(), RecordedRB(), RecordedBTree(2)
        for t in (avl, rb, bt):
            self.assertTrue(t.insert(42))
            self.assertFalse(t.insert(42))
            self.assertEqual(t.steps[-1].event_tag, "duplicate")
            self.assertTrue(t.search(42))
            self.assertFalse(t.search(99))
            self.assertTrue(t.delete(42))
            self.assertFalse(t.delete(42))
            with self.assertRaises(ValueError):
                t.apply("unknown_op", 1)
            for s in t.steps:
                self.assertTrue(s.invariant_ok)

        with self.assertRaises(ValueError):
            RecordedBTree(1)
        with self.assertRaises(TypeError):
            RecordedBTree(True)

        for cnt in (1, 2, 3, 14):
            ops = make_random_preset(cnt, seed=7)
            self.assertEqual(len(ops), cnt)
            rand_res = run_sequence(ops)
            for steps in rand_res.values():
                self.assertTrue(all(s.invariant_ok for s in steps))

        with self.assertRaises(ValueError):
            make_random_preset(0)
        with self.assertRaises(ValueError):
            make_random_preset(99)


if __name__ == "__main__":
    unittest.main()
