import unittest

try:
    import tkinter as tk
    from app import TreeVisualizerApp
except ImportError:
    tk = None  # type: ignore[assignment]
    TreeVisualizerApp = None  # type: ignore[assignment,misc]


def _tk_available() -> bool:
    if tk is None or TreeVisualizerApp is None:
        return False
    try:
        r = tk.Tk()
        r.withdraw()
        r.destroy()
        return True
    except tk.TclError:
        return False


@unittest.skipUnless(_tk_available(), "No display or Tkinter runtime available for GUI test")
class TestTreeVisualizerGUI(unittest.TestCase):
    def setUp(self) -> None:
        assert tk is not None and TreeVisualizerApp is not None
        self.root = tk.Tk()
        self.root.withdraw()
        self.app = TreeVisualizerApp(self.root)
        self.root.update_idletasks()

    def tearDown(self) -> None:
        self.app.close()

    def test_switching_trees_stepping_playback_and_custom_ops_no_window_jitter(self) -> None:
        self.root.update()
        init_w = self.root.winfo_width()
        init_h = self.root.winfo_height()

        for tree_key in ("AVL", "RB", "BTree"):
            self.app._active_tree.set(tree_key)
            self.app.render()
            self.app.jump_start()
            self.assertEqual(self.app._step_idx, 0)
            self.app.step_forward()
            self.assertEqual(self.app._step_idx, 1)
            self.app.jump_end()
            self.app.step_back()
            self.app.step_forward()
            self.root.update_idletasks()
            self.assertEqual(self.root.winfo_width(), init_w)
            self.assertEqual(self.root.winfo_height(), init_h)

        # Play / Pause lifecycle and timer cleanup
        self.app.toggle_play()
        self.assertTrue(self.app._playing)
        self.assertIsNotNone(self.app._after_id)
        self.app.step_forward()  # manual step pauses playback cleanly
        self.assertFalse(self.app._playing)
        self.assertIsNone(self.app._after_id)

        # Invalid custom inputs show warning without mutating steps
        before_steps = len(self.app._avl.steps)
        self.app._key_var.set("not_an_int")
        self.app.apply_custom("insert")
        self.assertEqual(len(self.app._avl.steps), before_steps)
        self.assertIn("integer key", self.app.note_lbl.cget("text"))

        self.app._key_var.set("100000")
        self.app.apply_custom("insert")
        self.assertEqual(len(self.app._avl.steps), before_steps)
        self.assertIn("-99999", self.app.note_lbl.cget("text"))

        # Valid custom Insert / Search / Delete
        self.app._key_var.set("77")
        self.app.apply_custom("insert")
        self.assertIn("77", self.app.note_lbl.cget("text"))
        self.app._key_var.set("77")
        self.app.apply_custom("search")
        self.assertIn("Found 77", self.app.note_lbl.cget("text"))
        self.app._key_var.set("77")
        self.app.apply_custom("delete")
        self.assertIn("Deleted 77", self.app.note_lbl.cget("text"))

        # Random workload and clear_all
        self.app.load_random()
        self.assertEqual(len(self.app._avl.steps), 15)
        self.app.clear_all()
        self.assertEqual(len(self.app._avl.steps), 1)


if __name__ == "__main__":
    unittest.main()
