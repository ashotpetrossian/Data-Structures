# Skip List (Probabilistic Ordered Set)

A layered linked list (used in **Redis Sorted Sets** and **LevelDB / RocksDB MemTables**) that maintains sorted elements with randomized express lanes. Achieves **$O(\log n)$ expected** search, insertion, deletion, and range queries without complex tree rotations — backed by flat forward-pointer towers and iterative teardown.

![Skip List express-lane staircase search animation](animation.svg)

---

## Core Idea & Expected $O(\log n)$ Proof

1. Level $0$ is a standard sorted singly-linked list of all $n$ elements.
2. Each inserted element is promoted to higher levels independently by coin flips with probability $p = 1/2$ (capped at `max_level`), so approximately $n / 2^k$ nodes appear on level $k$.
3. **Expected Height:** The probability that any of $n$ elements reaches level $k = c \log_2 n$ is at most $n \cdot (1/2)^{c \log_2 n} = n^{1 - c}$ (union bound), so height is $O(\log n)$ with high probability.
4. **Expected Search Cost:** Tracing a search path **backwards** from the target up to the head sentinel: at each node we climb upward with probability $p$ (moving up a level) and step left with probability $1 - p$. Reaching level $L = O(\log n)$ requires an expected $L / p = O(\log n)$ steps! $\blacksquare$

---

## Complexity

| Operation | Expected Time | Space |
| :--- | :--- | :--- |
| `contains` / `insert` / `remove` / `lower_bound` | $O(\log n)$ | $O(n)$ expected ($\approx 2n$ pointers for $p=0.5$) |
| `range_query(lo, hi)` | $O(\log n + k)$ | $O(k)$ output |

---

## Usage Guidance

**C++23 ([`skip_list.hpp`](skip_list.hpp)):**
```cpp
#include "data_structures/sequences/skip_list/skip_list.hpp"
ds::sequences::SkipList<int> sl;
for (int v : {3, 6, 7, 9, 12, 19, 25}) sl.insert(v);
auto lb = sl.lower_bound(15);      // 19
auto rng = sl.range_query(7, 19);  // {7, 9, 12, 19}
```

**Python 3 ([`skip_list.py`](skip_list.py)):**
```python
from skip_list import SkipList
sl: SkipList[int] = SkipList(seed=42)
for v in (3, 6, 7, 9, 12, 19, 25):
    sl.insert(v)
assert sl.range_query(7, 19) == [7, 9, 12, 19]
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R SkipList --output-on-failure
python -m unittest discover -s data_structures/sequences/skip_list
```
