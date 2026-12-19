#pragma once

#include <cstddef>
#include <map>
#include <queue>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace ds::strings {

struct AhoMatch {
    std::size_t pattern_id = 0;
    std::size_t start = 0; // inclusive start index in text
    std::size_t end = 0;   // exclusive end index in text

    [[nodiscard]] bool operator==(const AhoMatch&) const = default;
};

// Aho-Corasick Multi-Pattern String Matching Automaton backed by a flat vector arena.
// Zero raw pointers / leaks; supports duplicate patterns, exception-safe incremental
// add_pattern(), const queries after build(), and arbitrary string_view inputs.
class AhoCorasick {
public:
    AhoCorasick() : nodes_(1) {}

    explicit AhoCorasick(const std::vector<std::string>& patterns) : nodes_(1) {
        for (const auto& p : patterns) {
            (void)add_pattern(p);
        }
        build();
    }

    // Registers a non-empty pattern and returns its 0-based pattern ID.
    std::size_t add_pattern(std::string_view pattern) {
        if (pattern.empty()) {
            throw std::invalid_argument("AhoCorasick::add_pattern: pattern must be non-empty");
        }
        const std::size_t id = patterns_.size();
        const std::size_t orig_nodes = nodes_.size();
        std::size_t attach_state = 0;
        char attach_char = '\0';
        bool attached_new_edge = false;

        try {
            std::size_t state = 0;
            for (char c : pattern) {
                auto it = nodes_[state].next.find(c);
                if (it == nodes_[state].next.end()) {
                    const std::size_t next_id = nodes_.size();
                    nodes_.emplace_back();
                    if (!attached_new_edge) {
                        attach_state = state;
                        attach_char = c;
                        attached_new_edge = true;
                    }
                    nodes_[state].next.emplace(c, next_id);
                    state = next_id;
                } else {
                    state = it->second;
                }
            }
            patterns_.reserve(id + 1);
            nodes_[state].outputs.push_back(id);
            patterns_.emplace_back(pattern);
            built_ = false;
            return id;
        } catch (...) {
            if (attached_new_edge) {
                nodes_[attach_state].next.erase(attach_char);
            }
            nodes_.resize(orig_nodes);
            if (patterns_.size() > id) {
                patterns_.pop_back();
            }
            throw;
        }
    }

    // Computes BFS failure links and dictionary/output shortcut links across the trie arena.
    void build() {
        for (auto& node : nodes_) {
            node.fail = 0;
            node.dict_link = 0;
        }
        std::queue<std::size_t> q;
        for (const auto& [ch, child] : nodes_[0].next) {
            (void)ch;
            nodes_[child].fail = 0;
            nodes_[child].dict_link = 0;
            q.push(child);
        }

        while (!q.empty()) {
            const std::size_t u = q.front();
            q.pop();
            for (const auto& [ch, v] : nodes_[u].next) {
                std::size_t f = nodes_[u].fail;
                while (f != 0 && !nodes_[f].next.contains(ch)) {
                    f = nodes_[f].fail;
                }
                auto it = nodes_[f].next.find(ch);
                const std::size_t target = (it != nodes_[f].next.end()) ? it->second : 0U;
                nodes_[v].fail = target;
                nodes_[v].dict_link =
                    !nodes_[target].outputs.empty() ? target : nodes_[target].dict_link;
                q.push(v);
            }
        }
        built_ = true;
    }

    // Auto-building search on mutable automaton.
    [[nodiscard]] std::vector<AhoMatch> search(std::string_view text) {
        if (!built_) {
            build();
        }
        return search_built(text);
    }

    // Const-safe search (requires build() to have been called after the last add_pattern()).
    [[nodiscard]] std::vector<AhoMatch> search(std::string_view text) const {
        if (!built_) {
            throw std::logic_error("AhoCorasick::search const: call build() after add_pattern()");
        }
        return search_built(text);
    }

    [[nodiscard]] bool contains_any(std::string_view text) {
        if (!built_) {
            build();
        }
        return contains_any_built(text);
    }

    [[nodiscard]] bool contains_any(std::string_view text) const {
        if (!built_) {
            throw std::logic_error("AhoCorasick::contains_any const: call build() after add_pattern()");
        }
        return contains_any_built(text);
    }

    [[nodiscard]] bool is_built() const noexcept { return built_; }
    [[nodiscard]] std::size_t pattern_count() const noexcept { return patterns_.size(); }

    [[nodiscard]] const std::string& pattern(std::size_t id) const {
        if (id >= patterns_.size()) {
            throw std::out_of_range("AhoCorasick::pattern: id out of range");
        }
        return patterns_[id];
    }

private:
    struct Node {
        std::map<char, std::size_t> next;
        std::size_t fail = 0;
        std::size_t dict_link = 0;
        std::vector<std::size_t> outputs;
    };

    [[nodiscard]] std::vector<AhoMatch> search_built(std::string_view text) const {
        std::vector<AhoMatch> matches;
        if (patterns_.empty() || text.empty()) {
            return matches;
        }

        std::size_t state = 0;
        for (std::size_t i = 0; i < text.size(); ++i) {
            const char c = text[i];
            while (state != 0 && !nodes_[state].next.contains(c)) {
                state = nodes_[state].fail;
            }
            if (auto it = nodes_[state].next.find(c); it != nodes_[state].next.end()) {
                state = it->second;
            }

            for (std::size_t out = state; out != 0; out = nodes_[out].dict_link) {
                for (std::size_t pat_id : nodes_[out].outputs) {
                    const std::size_t len = patterns_[pat_id].size();
                    matches.push_back(AhoMatch{pat_id, i + 1 - len, i + 1});
                }
            }
        }
        return matches;
    }

    [[nodiscard]] bool contains_any_built(std::string_view text) const {
        if (patterns_.empty() || text.empty()) {
            return false;
        }
        std::size_t state = 0;
        for (char c : text) {
            while (state != 0 && !nodes_[state].next.contains(c)) {
                state = nodes_[state].fail;
            }
            if (auto it = nodes_[state].next.find(c); it != nodes_[state].next.end()) {
                state = it->second;
            }
            if (!nodes_[state].outputs.empty() || nodes_[state].dict_link != 0) {
                return true;
            }
        }
        return false;
    }

    std::vector<Node> nodes_;
    std::vector<std::string> patterns_;
    bool built_ = true;
};

} // namespace ds::strings
