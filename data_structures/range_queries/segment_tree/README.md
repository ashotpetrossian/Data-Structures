# Segment Tree & Lazy Propagation

A complete binary tree over array intervals supporting **$O(n)$ construction**, **$O(\log n)$ point updates**, **$O(\log n)$ associative range queries** (min, max, sum, GCD, XOR), and — via `LazySegmentTree` — **$O(\log n)$ range additions** with deferred tag propagation.

![Segment Tree lazy propagation range update and query animation](animation.svg)

---

## Core Idea & $O(\log n)$ Node-Visit Proof

Each tree node represents an interval $[l, r]$; leaves hold single elements $[i, i]$, and internal nodes store $\text{combine}(\text{left}, \text{right})$.

- **Why every query visits at most $4 \lceil \log_2 n \rceil$ nodes:** At each level of the tree, at most **2 boundary nodes** partially overlap $[q_l, q_r]$ and recurse into children — any node fully inside $[q_l, q_r]$ returns immediately in $O(1)$ without descending. Since tree height is $\lceil \log_2 n \rceil + 1$, total visited nodes are $\le 4 \log_2 n = O(\log n)$.
- **Lazy Propagation (`LazySegmentTree`):** When `range_add(ql, qr, delta)` fully covers a node $[l, r]$, we update its `sum` (`+= delta * len`) and `min` (`+= delta`), store `delta` in `lazy[node]`, and **stop immediately** instead of touching its $O(r - l)$ descendants. Pending tags are pushed down only when a future update descends past that node, and `const` queries accumulate carried tags on the fly without mutating tree state. $\blacksquare$

---

## Complexity

| Operation | Time Complexity | Space |
| :--- | :--- | :--- |
| Build from array | $O(n)$ | $O(n)$ ($\le 4n$ slots) |
| Point update / Range query (`SegmentTree`) | $O(\log n)$ | $O(\log n)$ stack |
| Range add / Range sum / Range min (`LazySegmentTree`) | $O(\log n)$ | $O(\log n)$ stack |

---

## Usage Guidance

**C++23 ([`segment_tree.hpp`](segment_tree.hpp)):**
```cpp
#include "data_structures/range_queries/segment_tree/segment_tree.hpp"
ds::range_queries::LazySegmentTree<std::int64_t> lst({2, 1, 5, 3, 4, 6, 2, 1});
lst.range_add(0, 3, 3);          // O(log n) deferred range add
auto s = lst.range_sum(2, 5);    // 24
auto m = lst.range_min(2, 5);    // 4
```

**Python 3 ([`segment_tree.py`](segment_tree.py)):**
```python
from segment_tree import LazySegmentTree, SegmentTree
lst = LazySegmentTree([2, 1, 5, 3, 4, 6, 2, 1])
lst.range_add(0, 3, 3)
assert lst.range_sum(2, 5) == 24
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R SegmentTree --output-on-failure
python -m unittest discover -s data_structures/range_queries/segment_tree
```
