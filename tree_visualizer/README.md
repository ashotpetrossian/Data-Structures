# Interactive Balanced Tree Visualizer (AVL vs Red-Black vs B-Tree)

A zero-dependency HiDPI dark-slate desktop application built with Python's standard `tkinter` that lets you switch between **AVL Tree rotations**, **Red-Black Tree recolorings & fixups**, and **B-Tree (`t = 2`) page splits & merges** with side-by-side live comparison metrics on the exact same operation sequence.

---

## Run the Visualizer

```bash
python tree_visualizer/main.py
```

---

## Features & Controls

- **Synced 3-Tree Comparison:** Switch between `AVL Tree`, `Red-Black Tree`, and `B-Tree (t=2)` at any step while the **Live Comparison Table** tracks `Height`, `Rotations`, `Recolors`, and `Splits/Merges` across all 3 structures simultaneously.
- **Interactive Operations:** Enter any integer key to run `Insert`, `Delete`, or `Search` live across all 3 trees.
- **Curated Presets:**
  - *Ascending Stress (`1..15`)* — worst-case sorted input comparing AVL rotations, RB recolors, and B-Tree splits.
  - *LR / RL Double Rotations* — triggers zig-zag AVL double rotations immediately.
  - *Red-Black Recolor Cascade* — triggers Red-Uncle Case 1 recolors and black-height growth.
  - *Build + Internal Deletes* — exercises root/internal deletion fixups and B-Tree borrows/merges.
  - *Random* — generates a fresh 14-operation workload.
- **Keyboard Shortcuts:** `Space` (Play/Pause), `Left` / `Right` (Step Back/Forward), `R` (Reset to Step 0).

---

## Run Visualizer Tests

```bash
python -m unittest discover -s tree_visualizer -v
```
