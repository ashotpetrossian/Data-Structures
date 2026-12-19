# Sparse Table ($O(1)$ Idempotent RMQ)

Precomputes answers for all power-of-two subranges in **$O(n \log n)$** time so any static range query for an **idempotent** operator ($\min$, $\max$, $\gcd$, bitwise `&` / `|`) is answered in exact **$O(1)$** time — zero floating-point `log2`/`pow`, using integer `std::bit_width`.

![Sparse Table overlapping power-of-two O(1) query animation](animation.svg)

---

## Core Idea & Correctness Proof

Define `table[k][i]` as the result of combining the $2^k$ elements starting at index $i$: `[i, i + 2^k - 1]`.

1. **Dynamic Programming Build ($O(n \log n)$):**
   $$\text{table}[0][i] = A[i], \qquad \text{table}[k][i] = \text{op}\!\big(\text{table}[k-1][i],\;\text{table}[k-1][i + 2^{k-1}]\big)$$
   for all $0 \le i \le n - 2^k$.
2. **$O(1)$ Overlapping Query:** Given any query $[L, R]$ of length $\ell = R - L + 1$, pick $k = \lfloor \log_2 \ell \rfloor$ so $2^k \le \ell < 2^{k+1}$. Then the two blocks $[L, L + 2^k - 1]$ and $[R - 2^k + 1, R]$ cover $[L, R]$ completely (possibly overlapping in the middle). Because $\text{op}(x, x) = x$ (**idempotence**), overlapping elements do not change the answer:
   $$\text{query}(L, R) = \text{op}\!\big(\text{table}[k][L],\;\text{table}[k][R - 2^k + 1]\big). \quad \blacksquare$$

---

## Complexity

| Operation | Time Complexity | Space |
| :--- | :--- | :--- |
| Preprocessing build | $O(n \log n)$ | $O(n \log n)$ |
| `query(left, right)` | **$O(1)$** | $O(1)$ |
| Point update | Not supported (static) | — |

---

## Usage Guidance

**C++23 ([`sparse_table.hpp`](sparse_table.hpp)):**
```cpp
#include "data_structures/range_queries/sparse_table/sparse_table.hpp"
ds::range_queries::SparseTable<int> st({7, 2, 3, 0, 5, 10, 3, 12});
int m = st.query(1, 6); // 0 in O(1)
```

**Python 3 ([`sparse_table.py`](sparse_table.py)):**
```python
from sparse_table import SparseTable
st = SparseTable([7, 2, 3, 0, 5, 10, 3, 12])
assert st.query(1, 6) == 0
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R SparseTable --output-on-failure
python -m unittest discover -s data_structures/range_queries/sparse_table
```
