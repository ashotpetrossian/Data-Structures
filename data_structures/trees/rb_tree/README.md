# Red-Black Tree

A self-balancing Binary Search Tree (used inside C++ `std::map` / `std::set` and Linux's CFS scheduler) that enforces 5 color invariants so the longest root-to-leaf path is **never more than twice the shortest path**, guaranteeing **$O(\log n)$** worst-case operations with at most **2 rotations on insert** and **3 rotations on delete**.

![Red-Black Tree insertion recoloring and rotation animation](animation.svg)

---

## The 5 Red-Black Invariants & Height Bound

1. Every node is either **Red** or **Black**.
2. The **root** is always **Black**.
3. Every `nullptr` leaf is considered **Black**.
4. **No Red–Red edge:** a Red node cannot have a Red child.
5. **Uniform Black-Height (`bh`):** every simple path from a node down to any descendant `nullptr` leaf contains the exact same number of Black nodes.

**Proof of $O(\log n)$ Height:**
By induction on height, any subtree rooted at $x$ with black-height $\text{bh}(x)$ contains at least $2^{\text{bh}(x)} - 1$ internal nodes. Because no two Red nodes are adjacent along any root-to-leaf path of length $h$, at least half of the nodes on the path are Black: $\text{bh}(\text{root}) \ge h / 2$. Therefore:
$$n \ge 2^{h/2} - 1 \implies h \le 2 \log_2(n + 1) = O(\log n). \quad \blacksquare$$

---

## Complexity

| Operation | Worst-Case Time | Max Rotations | Space |
| :--- | :--- | :--- | :--- |
| `insert` | $O(\log n)$ | $\le 2$ | $O(n)$ total |
| `remove` | $O(\log n)$ | $\le 3$ | $O(n)$ total |
| `contains` / `min` / `max` | $O(\log n)$ | $0$ | $O(1)$ |

---

## Usage Guidance

**C++23 ([`rb_tree.hpp`](rb_tree.hpp)):**
```cpp
#include "data_structures/trees/rb_tree/rb_tree.hpp"
ds::trees::RBTree<int> tree;
for (int v : {10, 20, 30, 15, 25}) tree.insert(v);
tree.remove(20);
bool valid = tree.verify_invariants(); // true
```

**Python 3 ([`rb_tree.py`](rb_tree.py)):**
```python
from rb_tree import RBTree
tree: RBTree[int] = RBTree()
for v in (10, 20, 30, 15, 25):
    tree.insert(v)
assert tree.verify_invariants()
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R RBTree --output-on-failure
python -m unittest discover -s data_structures/trees/rb_tree
```
