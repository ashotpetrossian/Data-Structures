# Fenwick Tree (Binary Indexed Tree)

A compact, cache-friendly array structure supporting **$O(n)$ construction**, **$O(\log n)$ point updates**, **$O(\log n)$ prefix & range sums**, and **$O(\log n)$ order-statistic search (`lower_bound`)** via two's-complement bit manipulation (`lsb(i) = i & -i`).

![Fenwick Tree lowest set bit prefix sum and update animation](animation.svg)

---

## Core Idea & Bit Decomposition Proof

Using a 1-based internal array `tree[1..n]`, each slot `tree[i]` stores the sum of the half-open range `(i - lsb(i), i]` of length $\text{lsb}(i) = 2^{v_2(i)}$ (the value of the lowest set bit of $i$).

- **Prefix sum (`i -= lsb(i)`):** Clearing the lowest set bit of $i$ partitions $[1, i]$ into at most $\lfloor \log_2 i \rfloor + 1$ disjoint dyadic blocks whose sums sit in `tree[]`.
- **Point update (`i += lsb(i)`):** Adding $\text{lsb}(i)$ jumps directly to the smallest ancestor block strictly containing index $i$, visiting at most $\lfloor \log_2 n \rfloor + 1$ entries.
- **Range sum `[l, r]`:** Because addition has an inverse (subtraction), $\sum_{k=l}^{r} a_k = \text{prefix}(r) - \text{prefix}(l - 1)$. *(Note: non-invertible queries like arbitrary range min/max require a Segment Tree or Sparse Table.)*
- **Binary lifting (`lower_bound`):** Walks powers of two from $2^{\lfloor \log_2 n \rfloor}$ down to $1$, greedily taking blocks while the accumulated prefix stays strictly below `target` — finding the $k$-th element in **$O(\log n)$** instead of $O(\log^2 n)$ binary search!

---

## Complexity

| Operation | Time Complexity | Space |
| :--- | :--- | :--- |
| Build from array | $O(n)$ | $O(n)$ |
| `add` / `set` / `prefix_sum` / `range_sum` | $O(\log n)$ | $O(1)$ auxiliary |
| `lower_bound` (binary lifting) | $O(\log n)$ | $O(1)$ auxiliary |

---

## Usage Guidance

**C++23 ([`fenwick_tree.hpp`](fenwick_tree.hpp)):**
```cpp
#include "data_structures/range_queries/fenwick_tree/fenwick_tree.hpp"
ds::range_queries::FenwickTree<std::int64_t> bit({3, 2, -1, 6, 5, 4, -3, 3});
bit.add(2, 5);
auto s = bit.range_sum(2, 5); // 19
```

**Python 3 ([`fenwick_tree.py`](fenwick_tree.py)):**
```python
from fenwick_tree import FenwickTree
bit = FenwickTree([3, 2, -1, 6, 5, 4, -3, 3])
bit.add(2, 5)
assert bit.range_sum(2, 5) == 19
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R FenwickTree --output-on-failure
python -m unittest discover -s data_structures/range_queries/fenwick_tree
```
