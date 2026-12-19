# Aho–Corasick Automaton

A linear-time multi-pattern string matching automaton that generalizes **KMP's failure function** onto a **Trie**. Using BFS-computed **failure links** and compressed **dictionary (output) links**, it finds every occurrence of $k$ patterns simultaneously in a single scan of text $T$ — powering antivirus signatures, intrusion detection, and syntax highlighters.

![Aho-Corasick failure and dictionary link scanning animation](animation.svg)

---

## Core Idea & Complexity Proof

1. **Trie Construction:** Insert all patterns $P_1, \dots, P_k$ into a flat vector-arena Trie of total size $M \le \sum |P_i|$.
2. **Failure Links (`fail[v]`):** Via BFS from the root, `fail[v]` points to the longest proper suffix of node $v$'s string that exists in the Trie. Whenever a character mismatches at state $u$, the automaton follows `fail[u]` without ever rewinding the text cursor $i$.
3. **Dictionary / Output Links (`dict_link[v]`):** Points to the nearest strict suffix along the `fail` chain that actually ends a dictionary pattern, so overlapping suffix matches (such as `"he"` inside `"she"`) are emitted in $O(1)$ per match!

**Amortized Linear Scan Proof:**
Each text character advances trie depth by at most $+1$. Every failure-link fallback strictly decreases trie depth by at least $-1$. Since depth is always $\ge 0$, the total number of failure fallbacks across the entire text scan is at most $|T|$, giving **$O(|T| \log \Sigma + z)$** total scan time (or $O(|T| + z)$ with a fixed array alphabet), where $z$ is the number of reported matches. $\blacksquare$

---

## Complexity

| Phase | Time Complexity | Space |
| :--- | :--- | :--- |
| Build Trie + BFS Failure/Dict Links | $O\!\left(\sum |P_i| \cdot \log \Sigma\right)$ | $O\!\left(\sum |P_i|\right)$ |
| `search(text)` (all $z$ matches) | $O(|T| \log \Sigma + z)$ | $O(z)$ output |

---

## Usage Guidance

**C++23 ([`aho_corasick.hpp`](aho_corasick.hpp)):**
```cpp
#include "data_structures/strings/aho_corasick/aho_corasick.hpp"
ds::strings::AhoCorasick ac({"he", "she", "his", "hers"});
auto hits = ac.search("ushers"); // "she" [1,4), "he" [2,4), "hers" [2,6)
```

**Python 3 ([`aho_corasick.py`](aho_corasick.py)):**
```python
from aho_corasick import AhoCorasick
ac = AhoCorasick(["he", "she", "his", "hers"])
hits = ac.search("ushers")
```

**Run Dedicated Tests:**
```bash
ctest --test-dir build -R AhoCorasick --output-on-failure
python -m unittest discover -s data_structures/strings/aho_corasick
```
