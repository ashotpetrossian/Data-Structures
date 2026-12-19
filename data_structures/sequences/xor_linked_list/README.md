# XOR Linked List

A memory-efficient doubly-linked list that stores only a **single link word** per node (`link = prev ⊕ next`) instead of separate `prev` and `next` pointers — halving link memory while supporting full **bidirectional traversal** (`std::bidirectional_iterator`) and **$O(1)$ list reversal**.

![XOR Linked List bitwise decoding and O(1) reverse animation](animation.svg)

---

## Core Idea & Bitwise Decoding Identity

Because bitwise XOR is self-inverse ($A \oplus B \oplus A = B$):
- Each node stores `link = addr(prev) ^ addr(next)` (with `0` representing `nullptr`).
- Moving forward from `prev` to `curr`:
  $$\text{addr}(\text{next}) = \text{addr}(\text{prev}) \oplus \text{curr.link}.$$
- Moving backward from `next` to `curr`:
  $$\text{addr}(\text{prev}) = \text{addr}(\text{next}) \oplus \text{curr.link}.$$
- **$O(1)$ Reversal:** Because $\text{prev} \oplus \text{next} = \text{next} \oplus \text{prev}$, every node's `link` field is completely symmetric — simply swapping `head` and `tail` reverses the entire list in $O(1)$ time!
- **Safe Teardown:** `clear()` saves `prev_addr` as a `std::uintptr_t` *before* calling `delete curr`, avoiding indeterminate-pointer-read UB.

---

## Complexity

| Operation | Time Complexity | Link Memory / Node |
| :--- | :--- | :--- |
| `push_front` / `push_back` / `pop_front` / `pop_back` | $O(1)$ | 1 word (`uintptr_t`) |
| `reverse()` | **$O(1)$** | — |
| `insert(pos)` / `erase(pos)` | $O(n)$ | — |

---

## Usage Guidance

**C++23 ([`xor_linked_list.hpp`](xor_linked_list.hpp)):**
```cpp
#include "data_structures/sequences/xor_linked_list/xor_linked_list.hpp"
ds::sequences::XorLinkedList<int> list;
list.push_back(10); list.push_back(20); list.push_back(30);
list.reverse(); // O(1) -> [30, 20, 10]
```

**Python 3 ([`xor_linked_list.py`](xor_linked_list.py)):**
```python
from xor_linked_list import XorLinkedList
lst: XorLinkedList[int] = XorLinkedList()
for v in (10, 20, 30):
    lst.push_back(v)
lst.reverse()
assert lst.to_list() == [30, 20, 10]
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R XorLinkedList --output-on-failure
python -m unittest discover -s data_structures/sequences/xor_linked_list
```
