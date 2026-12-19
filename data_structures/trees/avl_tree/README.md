# AVL Tree (Self-Balancing BST)

A strictly height-balanced Binary Search Tree maintaining the invariant $|\text{height}(\text{left}) - \text{height}(\text{right})| \le 1$ at every node using cached subtree heights and $O(1)$ **LL, RR, LR, and RL rotations**.

![AVL Tree LR double rotation and RR left rotation animation](animation.svg)

---

## Core Invariant & Why Height Is $O(\log n)$

Every node stores its exact subtree `height` (`0` for `nullptr`, `1` for a leaf) and balance factor:
$$\text{BF}(u) = \text{height}(u.\text{left}) - \text{height}(u.\text{right}) \in \{-1, 0, +1\}.$$

**Proof of $O(\log n)$ Height (Fibonacci Lower Bound):**
Let $N(h)$ be the minimum number of nodes in an AVL tree of height $h$. Clearly $N(0) = 0$, $N(1) = 1$, and for $h \ge 2$ the tightest unbalanced subtrees have heights $h - 1$ and $h - 2$:
$$N(h) = 1 + N(h - 1) + N(h - 2) = F_{h+2} - 1 \ge \frac{\varphi^{h+2}}{\sqrt{5}} - 1,$$
where $\varphi = \frac{1 + \sqrt{5}}{2} \approx 1.618$. Solving for $h$ yields $h < 1.44 \log_2(n + 2) - 0.328 = O(\log n)$. Because every rotation updates only $O(1)$ pointers and cached heights, `insert`, `remove`, and `contains` all run in worst-case **$O(\log n)$** time. $\blacksquare$

---

## Complexity

| Operation | Worst-Case Time | Space |
| :--- | :--- | :--- |
| `insert` / `remove` / `contains` | $O(\log n)$ | $O(n)$ total |
| `min` / `max` | $O(\log n)$ | $O(1)$ |
| `inorder` / `level_order` | $O(n)$ | $O(n)$ |

---

## Usage Guidance

**C++23 ([`avl_tree.hpp`](avl_tree.hpp)):**
```cpp
#include "data_structures/trees/avl_tree/avl_tree.hpp"
ds::trees::AVLTree<int> tree;
tree.insert(30); tree.insert(10); tree.insert(20); // LR rotation -> root 20
bool ok = tree.verify_invariants(); // true
```

**Python 3 ([`avl_tree.py`](avl_tree.py)):**
```python
from avl_tree import AVLTree
tree: AVLTree[int] = AVLTree()
for v in (30, 10, 20):
    tree.insert(v)
assert tree.level_order() == [20, 10, 30]
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R AVLTree --output-on-failure
python -m unittest discover -s data_structures/trees/avl_tree
```
