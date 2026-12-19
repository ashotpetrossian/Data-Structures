# Data Structures — Modern C++23 & Python 3 Library

[![Data-Structures CI](https://github.com/ashotpetrossian/Data-Structures/actions/workflows/ci.yml/badge.svg)](https://github.com/ashotpetrossian/Data-Structures/actions/workflows/ci.yml)

A clean, self-contained library of **13 advanced & systems data structures** across Balanced Trees, Range Queries, String Automata, Low-Level & Probabilistic Sequences, and Disjoint Sets — plus an interactive **AVL vs Red-Black vs B-Tree Desktop Visualizer**.

Every single data structure lives in its own topic directory under `data_structures/<topic>/<name>/` with **6 synchronized artifacts**:
- **`<ds>.hpp`** — Header-only C++23 implementation (`namespace ds::<topic>`), RAII/Rule-of-5, zero raw leaks, zero `std::cout`, bounds-checked
- **`<ds>.py`** — Idiomatic Python 3 implementation with type hints and exact behavioral parity
- **`<ds>_test.cpp`** — Dedicated GoogleTest suite (randomized oracle stress tests, invariant verifiers, Rule-of-5 & boundary checks)
- **`test_<ds>.py`** — Dedicated Python `unittest` suite
- **`animation.svg`** — Self-playing looping SVG animation embedded directly in the structure's guide
- **`README.md`** — Core idea, invariants & complexity proof, Big-O table, and usage guidance

---

## Repository Structure

```text
Data-Structures/
├── data_structures/
│   ├── trees/                    # AVL Tree, Red-Black Tree, B-Tree
│   ├── range_queries/            # Fenwick Tree (BIT), Segment Tree + Lazy, Sparse Table
│   ├── strings/                  # Trie (Prefix Tree), Aho-Corasick Automaton
│   ├── sequences/                # Ring Buffer, XOR Linked List, Skip List, MRU Queue
│   └── disjoint_set/             # Union-Find (DSU)
├── tree_visualizer/              # Interactive Tkinter AVL vs Red-Black vs B-Tree visualizer
├── .github/workflows/ci.yml      # Multi-OS C++23, ASan/UBSan, Python & SVG CI
├── CMakeLists.txt
├── LICENSE
└── README.md
```

---

## Data Structures Catalog (13 / 13)

### Balanced & Multi-Way Trees (3)

| Data Structure | C++23 | Python 3 | Core Operations | Space | Guide & Animation |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **AVL Tree** | [`avl_tree.hpp`](data_structures/trees/avl_tree/avl_tree.hpp) | [`avl_tree.py`](data_structures/trees/avl_tree/avl_tree.py) | $O(\log n)$ insert / remove / search | $O(n)$ | [Guide + SVG](data_structures/trees/avl_tree/README.md) |
| **Red-Black Tree** | [`rb_tree.hpp`](data_structures/trees/rb_tree/rb_tree.hpp) | [`rb_tree.py`](data_structures/trees/rb_tree/rb_tree.py) | $O(\log n)$ ($\le 2$ insert / $\le 3$ delete rot.) | $O(n)$ | [Guide + SVG](data_structures/trees/rb_tree/README.md) |
| **B-Tree ($t \ge 2$)** | [`b_tree.hpp`](data_structures/trees/b_tree/b_tree.hpp) | [`b_tree.py`](data_structures/trees/b_tree/b_tree.py) | $O(t \log_t n)$ CPU / $O(\log_t n)$ pages | $O(n)$ | [Guide + SVG](data_structures/trees/b_tree/README.md) |

### Range Query Structures (3)

| Data Structure | C++23 | Python 3 | Core Operations | Space | Guide & Animation |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Fenwick Tree (BIT)** | [`fenwick_tree.hpp`](data_structures/range_queries/fenwick_tree/fenwick_tree.hpp) | [`fenwick_tree.py`](data_structures/range_queries/fenwick_tree/fenwick_tree.py) | $O(n)$ build, $O(\log n)$ update/sum/lifting | $O(n)$ | [Guide + SVG](data_structures/range_queries/fenwick_tree/README.md) |
| **Segment Tree & Lazy** | [`segment_tree.hpp`](data_structures/range_queries/segment_tree/segment_tree.hpp) | [`segment_tree.py`](data_structures/range_queries/segment_tree/segment_tree.py) | $O(n)$ build, $O(\log n)$ range add/sum/min | $O(n)$ | [Guide + SVG](data_structures/range_queries/segment_tree/README.md) |
| **Sparse Table** | [`sparse_table.hpp`](data_structures/range_queries/sparse_table/sparse_table.hpp) | [`sparse_table.py`](data_structures/range_queries/sparse_table/sparse_table.py) | $O(n \log n)$ build, **$O(1)$** idempotent RMQ | $O(n \log n)$ | [Guide + SVG](data_structures/range_queries/sparse_table/README.md) |

### String Structures (2)

| Data Structure | C++23 | Python 3 | Core Operations | Space | Guide & Animation |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Trie (Prefix Tree)** | [`trie.hpp`](data_structures/strings/trie/trie.hpp) | [`trie.py`](data_structures/strings/trie/trie.py) | $O(L \log \Sigma)$ insert/remove/prefix/autocomplete | $O(\sum |w|)$ | [Guide + SVG](data_structures/strings/trie/README.md) |
| **Aho–Corasick Automaton** | [`aho_corasick.hpp`](data_structures/strings/aho_corasick/aho_corasick.hpp) | [`aho_corasick.py`](data_structures/strings/aho_corasick/aho_corasick.py) | $O(\sum |P| \log \Sigma)$ build, $O(|T|\log\Sigma + z)$ scan | $O(\sum |P|)$ | [Guide + SVG](data_structures/strings/aho_corasick/README.md) |

### Sequences & Probabilistic Structures (4)

| Data Structure | C++23 | Python 3 | Core Operations | Space | Guide & Animation |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Ring Buffer (Circular Deque)** | [`ring_buffer.hpp`](data_structures/sequences/ring_buffer/ring_buffer.hpp) | [`ring_buffer.py`](data_structures/sequences/ring_buffer/ring_buffer.py) | $O(1)$ amortized ends, $O(1)$ random access | $O(n)$ | [Guide + SVG](data_structures/sequences/ring_buffer/README.md) |
| **XOR Linked List** | [`xor_linked_list.hpp`](data_structures/sequences/xor_linked_list/xor_linked_list.hpp) | [`xor_linked_list.py`](data_structures/sequences/xor_linked_list/xor_linked_list.py) | $O(1)$ ends & **$O(1)$ `reverse()`** (1 ptr/node) | $O(n)$ | [Guide + SVG](data_structures/sequences/xor_linked_list/README.md) |
| **Skip List** | [`skip_list.hpp`](data_structures/sequences/skip_list/skip_list.hpp) | [`skip_list.py`](data_structures/sequences/skip_list/skip_list.py) | $O(\log n)$ expected search/insert/remove/range | $O(n)$ | [Guide + SVG](data_structures/sequences/skip_list/README.md) |
| **MRU Queue** | [`mru_queue.hpp`](data_structures/sequences/mru_queue/mru_queue.hpp) | [`mru_queue.py`](data_structures/sequences/mru_queue/mru_queue.py) | $O(\log n)$ amortized `fetch(k)` + compaction | $O(n)$ | [Guide + SVG](data_structures/sequences/mru_queue/README.md) |

### Disjoint Set (1)

| Data Structure | C++23 | Python 3 | Core Operations | Space | Guide & Animation |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Union-Find (DSU)** | [`union_find.hpp`](data_structures/disjoint_set/union_find/union_find.hpp) | [`union_find.py`](data_structures/disjoint_set/union_find/union_find.py) | $O(\alpha(n))$ amortized `find` / `unite` | $O(n)$ | [Guide + SVG](data_structures/disjoint_set/union_find/README.md) |

---

## Interactive Balanced Tree Visualizer (AVL vs Red-Black vs B-Tree)

A zero-dependency HiDPI desktop application ([`tree_visualizer/`](tree_visualizer/)) lets you switch between **AVL Tree**, **Red-Black Tree**, and **B-Tree (`t = 2`)** on the exact same operation sequence, step through rotations, recolorings, and page splits, run live `Insert` / `Delete` / `Search`, and compare live metrics side-by-side.

```bash
python tree_visualizer/main.py
```

See [`tree_visualizer/README.md`](tree_visualizer/README.md) for controls, presets, keyboard shortcuts, and automated tests.

---

## Quick Start & Testing

### C++23 + GoogleTest (CMake 3.24+)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Run a single data structure's GoogleTest suite by name:
```bash
ctest --test-dir build -C Release -R RBTree --output-on-failure
```

### Python 3 (`unittest`, zero external dependencies)

Run a single suite or the visualizer tests:
```bash
python -m unittest discover -s data_structures/trees/rb_tree -v
python -m unittest discover -s tree_visualizer -v
```

Run all 13 Python test suites:
```bash
python -c "import pathlib, subprocess, sys; [sys.exit(rc) for p in sorted(f.parent for f in pathlib.Path('data_structures').rglob('animation.svg')) if (rc := subprocess.call([sys.executable, '-m', 'unittest', 'discover', '-s', str(p)])) != 0]"
```
