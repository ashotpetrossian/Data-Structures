"""Entry point for the interactive AVL vs Red-Black vs B-Tree Desktop Visualizer."""

from __future__ import annotations

import tkinter as tk

from app import TreeVisualizerApp, enable_windows_hidpi


def main() -> None:
    enable_windows_hidpi()
    root = tk.Tk()
    TreeVisualizerApp(root)
    root.mainloop()


if __name__ == "__main__":
    main()
