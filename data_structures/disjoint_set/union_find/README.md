# Disjoint Set Union (Union-Find)

Tracks a partition of elements into disjoint sets supporting near-constant **$O(\alpha(n))$** amortized `find`, `unite`, and `connected` queries by combining **union by size** with **iterative path compression** — foundational for Kruskal's MST, dynamic connectivity, and equivalence classes.

![Union-Find union by size and path compression animation](animation.svg)

---

## Core Idea & Inverse Ackermann Bound

1. **Union by Size:** Always attach the smaller tree's root underneath the larger tree's root. Any time a node's depth increases by $1$, its component size at least **doubles**, guaranteeing tree height $\le \lfloor \log_2 n \rfloor$ even without path compression.
2. **Iterative Path Compression:** During `find(x)`, once the root $r$ is found, a second iterative pass rewires every visited node directly to $r$ (`parent[v] = r`).
3. **Tarjan's Amortized Bound:** Combining union by size (or rank) with path compression achieves **$O(\alpha(n))$** amortized time per operation, where $\alpha(n)$ is the inverse Ackermann function ($\alpha(n) \le 4$ for all $n \le 2^{65536}$ — practically $O(1)$!).

---

## Complexity

| Operation | Amortized Time | Space |
| :--- | :--- | :--- |
| `find` / `unite` / `connected` / `component_size` | $O(\alpha(n))$ | $O(n)$ total |
| `add_element` | $O(1)$ amortized | $O(1)$ |
| `components` / `reset` | $O(n)$ | $O(n)$ |

---

## Usage Guidance

**C++23 ([`union_find.hpp`](union_find.hpp)):**
```cpp
#include "data_structures/disjoint_set/union_find/union_find.hpp"
ds::disjoint_set::UnionFind uf(6);
uf.unite(0, 1); uf.unite(2, 3); uf.unite(1, 3);
bool same = uf.connected(0, 2); // true
auto comps = uf.num_components(); // 3
```

**Python 3 ([`union_find.py`](union_find.py)):**
```python
from union_find import UnionFind
uf = UnionFind(6)
uf.unite(0, 1); uf.unite(2, 3); uf.unite(1, 3)
assert uf.connected(0, 2) and uf.component_size(0) == 4
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R UnionFind --output-on-failure
python -m unittest discover -s data_structures/disjoint_set/union_find
```
