# B-Tree (Balanced Multi-Way Search Tree)

A disk- and cache-friendly self-balancing multi-way search tree (the backbone of SQLite, PostgreSQL, MySQL InnoDB, and modern filesystems) parameterized by **minimum degree $t \ge 2$**. Every non-root node stores between $t - 1$ and $2t - 1$ sorted keys, and **all leaves sit at the exact same depth**.

![B-Tree node splitting and median promotion animation](animation.svg)

---

## Core Invariants & Logarithmic Height Proof

For minimum degree $t \ge 2$:
1. Every non-root node holds at least $t - 1$ keys; every node holds at most $2t - 1$ keys.
2. Every internal node with $k$ keys has exactly $k + 1$ children partitioning the key space.
3. All leaves appear at the exact same depth $h$.
4. **Proactive splitting / filling:** During top-down `insert`, any full node ($2t - 1$ keys) is split on the way down by promoting its median key upward; during `remove`, any child with only $t - 1$ keys borrows from a sibling or merges before descending.

**Height Bound Proof:**
For $n \ge 1$ keys and height $h$ (counting edges from root to leaves), the root has at least $1$ key ($2$ children) and every node at depth $d \ge 1$ has at least $t - 1$ keys ($t$ children). Summing keys across levels gives:
$$n \ge 1 + (t - 1) \sum_{i=1}^{h} 2 t^{i - 1} = 1 + 2(t^h - 1) = 2t^h - 1 \implies h \le \log_t \!\left(\frac{n + 1}{2}\right).$$
With $t = 500$ (a typical 4 KB database page), a B-Tree of height $3$ indexes over **100 million keys** in just 3 disk/cache lookups! $\blacksquare$

---

## Complexity

| Operation | Node Reads / Disk I/O | CPU Time | Space |
| :--- | :--- | :--- | :--- |
| `contains` / `insert` / `remove` | $O(\log_t n)$ | $O(t \log_t n)$ | $O(n)$ total |
| `inorder` | $O(n / t)$ | $O(n)$ | $O(n)$ |

---

## Usage Guidance

**C++23 ([`b_tree.hpp`](b_tree.hpp)):**
```cpp
#include "data_structures/trees/b_tree/b_tree.hpp"
ds::trees::BTree<int> bt(/*min_degree=*/2);
for (int v : {10, 20, 30, 40, 50}) bt.insert(v);
bt.remove(20);
bool valid = bt.verify_invariants(); // true
```

**Python 3 ([`b_tree.py`](b_tree.py)):**
```python
from b_tree import BTree
bt: BTree[int] = BTree(min_degree=2)
for v in (10, 20, 30, 40):
    bt.insert(v)
assert bt.level_order_nodes() == [[20], [10], [30, 40]]
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R BTree --output-on-failure
python -m unittest discover -s data_structures/trees/b_tree
```
