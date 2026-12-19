# Ring Buffer (Circular Deque)

A contiguous, cache-friendly circular double-ended buffer backed by raw uninitialized memory (`std::allocator` + `std::construct_at` / `std::destroy_at`). Supports **$O(1)$ amortized** `push_front`, `push_back`, `pop_front`, and `pop_back`, **$O(1)$ random access**, immediate destruction on pop, non-default-constructible types, and strong exception-safe doubling.

![Ring Buffer wrap-around and dynamic growth animation](animation.svg)

---

## Core Idea & Amortized Doubling Proof

Instead of shifting elements on `pop_front` ($O(n)$ in `std::vector`), a Ring Buffer maintains a modular `head` index and `size` inside a contiguous array of length `cap`:
- `push_front` decrements `head` modulo `cap` (wrapping `0 -> cap - 1`).
- `push_back` writes at `(head + size) mod cap`.
- `pop_front` / `pop_back` immediately call `std::destroy_at` on the popped slot so resource-owning objects release immediately.
- When `size == cap`, the buffer allocates `2 * cap` raw slots, moves elements via `std::move_if_noexcept` in linearized order starting at `head = 0`, and frees the old storage.

**Amortized $O(1)$ Proof (Accounting Method):** Charge $3$ credits per `push`: $1$ pays for the immediate construction, and $2$ sit saved on the newly inserted element. By the time capacity doubles from $C$ to $2C$, at least $C / 2$ new elements have been inserted since the previous resize — providing $2 \cdot (C/2) = C$ banked credits, which exactly pays for moving all $C$ elements to the new array. $\blacksquare$

---

## Complexity

| Operation | Time Complexity | Space |
| :--- | :--- | :--- |
| `push_front` / `push_back` / `emplace_*` | $O(1)$ amortized | $O(n)$ contiguous |
| `pop_front` / `pop_back` | $O(1)$ worst-case | $O(1)$ |
| `front` / `back` / `at(i)` | $O(1)$ worst-case | $O(1)$ |

---

## Usage Guidance

**C++23 ([`ring_buffer.hpp`](ring_buffer.hpp)):**
```cpp
#include "data_structures/sequences/ring_buffer/ring_buffer.hpp"
ds::sequences::RingBuffer<int> rb(4);
rb.push_back(1); rb.push_back(2); rb.push_front(0);
rb.pop_front(); // immediately destroys element at head
```

**Python 3 ([`ring_buffer.py`](ring_buffer.py)):**
```python
from ring_buffer import RingBuffer
rb: RingBuffer[int] = RingBuffer(4)
rb.push_back(1); rb.push_front(0)
assert rb.to_list() == [0, 1]
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R RingBuffer --output-on-failure
python -m unittest discover -s data_structures/sequences/ring_buffer
```
