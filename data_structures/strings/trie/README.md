# Trie (Prefix Tree)

A rooted character-edge tree storing strings by shared prefixes, enabling **$O(L)$** exact lookup, prefix existence, prefix word counts, safe branch-pruning deletion, and sorted autocomplete — completely independent of the total number of stored words $N$.

![Trie insertion, autocomplete, and safe branch-pruning removal animation](animation.svg)

---

## Core Idea & Invariants

- Each edge represents a single character; every node stores `is_word` and `subtree_words` (total words in its subtree).
- **Safe deletion:** To remove a word of length $L$, we clear `is_word`, decrement `subtree_words` along the $L$ edges, and erase a child edge bottom-up **only when `subtree_words == 0`**. This preserves `root` and any shorter prefix words (e.g., deleting `"card"` prunes `'d'` while keeping `"car"`).
- **Lookup complexity:** Depends strictly on query length $L$ (plus $O(L \log \Sigma)$ with ordered maps for sorted autocomplete), never on dictionary size $N$.

---

## Complexity

| Operation | Time Complexity | Space |
| :--- | :--- | :--- |
| `insert` / `contains` / `remove` | $O(L \log \Sigma)$ | $O(\sum |w|)$ total |
| `starts_with` / `count_words_with_prefix` | $O(L \log \Sigma)$ | $O(1)$ auxiliary |
| `autocomplete(prefix)` | $O(L \log \Sigma + \text{output})$ | $O(\text{output})$ |

---

## Usage Guidance

**C++23 ([`trie.hpp`](trie.hpp)):**
```cpp
#include "data_structures/strings/trie/trie.hpp"
ds::strings::Trie trie;
trie.insert("cat"); trie.insert("car"); trie.insert("card");
auto matches = trie.autocomplete("ca"); // {"car", "card", "cat"}
trie.remove("card");                    // safely preserves "car"
```

**Python 3 ([`trie.py`](trie.py)):**
```python
from trie import Trie
trie = Trie()
for w in ("cat", "car", "card"):
    trie.insert(w)
assert trie.autocomplete("ca") == ["car", "card", "cat"]
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R Trie --output-on-failure
python -m unittest discover -s data_structures/strings/trie
```
