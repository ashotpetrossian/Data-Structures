# MRU Queue (Most-Recently-Used Queue)

A 1-based ordered queue supporting **`fetch(k)`** — retrieving the $k$-th element and moving it to the back — in **$O(\log n)$ amortized time** by reusing [`FenwickTree`](../../range_queries/fenwick_tree/README.md) with **$O(\log n)$ binary lifting** and automatic tombstone compaction for unlimited fetches.

![MRU Queue Fenwick lifting, tombstoning, and compaction animation](animation.svg)

---

## Core Idea & Amortized Complexity Proof

A naive array shifts $O(n)$ elements on every `fetch(k)`. Instead:
1. Store elements in a slot buffer of capacity $2n$ paired with a [`FenwickTree`](../../range_queries/fenwick_tree/fenwick_tree.hpp) where slot $i$ has occupancy `1` if live and `0` if tombstoned.
2. **`fetch(k)` in $O(\log n)$:** Use `bit.lower_bound(k)` (BIT binary lifting) to locate the exact $k$-th live slot `pos` in $O(\log n)$ (faster than $O(\log^2 n)$ binary search!), tombstone `pos` (`bit.add(pos, -1)`), and append the fetched element at `tail` (`bit.add(tail, +1)`).
3. **Automatic Compaction ($O(1)$ amortized):** Whenever `tail` reaches buffer capacity $2n$ (after at least $n$ fetches), we pack the $n$ live elements back into `[0..n-1]` and rebuild the Fenwick tree in $O(n)$ linear time — costing $O(n) / n = O(1)$ amortized per fetch while eliminating any fixed fetch limit! $\blacksquare$

---

## Complexity

| Operation | Time Complexity | Space |
| :--- | :--- | :--- |
| Build from $n$ elements | $O(n)$ | $O(n)$ ($2n$ slots) |
| `fetch(k)` | $O(\log n)$ amortized | $O(1)$ auxiliary |
| `peek(k)` | $O(\log n)$ worst-case | $O(1)$ |

---

## Usage Guidance

**C++23 ([`mru_queue.hpp`](mru_queue.hpp)):**
```cpp
#include "data_structures/sequences/mru_queue/mru_queue.hpp"
ds::sequences::MRUQueue<int> q(8);
int a = q.fetch(3); // 3 moved to back
int b = q.fetch(5); // 6 moved to back
```

**Python 3 ([`mru_queue.py`](mru_queue.py)):**
```python
from mru_queue import MRUQueue
q: MRUQueue[int] = MRUQueue(8)
assert q.fetch(3) == 3
assert q.fetch(5) == 6
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R MRUQueue --output-on-failure
python -m unittest discover -s data_structures/sequences/mru_queue
```
