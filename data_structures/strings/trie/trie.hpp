#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ds::strings {

// Prefix Tree (Trie) with RAII std::unique_ptr nodes, iterative teardown & autocomplete,
// strong exception-safe insert, unsigned-byte lexicographical ordering, and safe pruning remove.
class Trie {
public:
    Trie() : root_(std::make_unique<Node>()) {}

    Trie(const Trie& other) : root_(clone_tree(other.root_.get())), size_(other.size_) {}

    Trie& operator=(const Trie& other) {
        if (this != &other) {
            Trie copy(other);
            swap(copy);
        }
        return *this;
    }

    Trie(Trie&& other) noexcept : root_(std::move(other.root_)), size_(other.size_) {
        other.size_ = 0;
    }

    Trie& operator=(Trie&& other) noexcept {
        if (this != &other) {
            destroy_tree(std::move(root_));
            root_ = std::move(other.root_);
            size_ = other.size_;
            other.size_ = 0;
        }
        return *this;
    }

    ~Trie() noexcept { destroy_tree(std::move(root_)); }

    void swap(Trie& other) noexcept {
        using std::swap;
        swap(root_, other.root_);
        swap(size_, other.size_);
    }

    // Strong exception-safe insert: allocates missing suffix chain before mutating counts.
    bool insert(std::string_view word) {
        if (root_ == nullptr) {
            root_ = std::make_unique<Node>();
        }
        std::vector<Node*> existing_path;
        existing_path.reserve(word.size() + 1);
        Node* curr = root_.get();
        existing_path.push_back(curr);

        std::size_t idx = 0;
        while (idx < word.size()) {
            auto it = curr->children.find(word[idx]);
            if (it == curr->children.end()) {
                break;
            }
            curr = it->second.get();
            existing_path.push_back(curr);
            ++idx;
        }

        if (idx == word.size()) {
            if (curr->is_word) {
                return false;
            }
            for (Node* n : existing_path) {
                ++n->subtree_words;
            }
            curr->is_word = true;
            ++size_;
            return true;
        }

        // Build entire missing suffix chain off-tree so OOM leaves existing trie untouched.
        std::unique_ptr<Node> branch = std::make_unique<Node>();
        Node* tail = branch.get();
        tail->subtree_words = 1;
        for (std::size_t j = idx + 1; j < word.size(); ++j) {
            auto next = std::make_unique<Node>();
            next->subtree_words = 1;
            Node* next_raw = next.get();
            tail->children.emplace(word[j], std::move(next));
            tail = next_raw;
        }
        tail->is_word = true;

        // Commit point: single map insertion into existing parent, then noexcept count updates.
        curr->children.emplace(word[idx], std::move(branch));
        for (Node* n : existing_path) {
            ++n->subtree_words;
        }
        ++size_;
        return true;
    }

    [[nodiscard]] bool contains(std::string_view word) const noexcept {
        const Node* node = walk(word);
        return node != nullptr && node->is_word;
    }

    [[nodiscard]] bool starts_with(std::string_view prefix) const noexcept {
        const Node* node = walk(prefix);
        return node != nullptr && node->subtree_words > 0;
    }

    [[nodiscard]] std::size_t count_words_with_prefix(std::string_view prefix) const noexcept {
        const Node* node = walk(prefix);
        return node == nullptr ? 0U : node->subtree_words;
    }

    // Removes word if present, pruning only dead leaf branches while preserving root & prefix words.
    bool remove(std::string_view word) {
        if (root_ == nullptr || !contains(word)) {
            return false;
        }
        std::vector<std::pair<Node*, char>> path;
        path.reserve(word.size());

        Node* curr = root_.get();
        --curr->subtree_words;
        for (char c : word) {
            path.emplace_back(curr, c);
            curr = curr->children.find(c)->second.get();
            --curr->subtree_words;
        }
        curr->is_word = false;
        --size_;

        for (auto it = path.rbegin(); it != path.rend(); ++it) {
            Node* parent = it->first;
            const char edge = it->second;
            auto child_it = parent->children.find(edge);
            if (child_it->second->subtree_words == 0) {
                parent->children.erase(child_it);
            } else {
                break;
            }
        }
        return true;
    }

    // Iterative DFS returning all stored words sharing prefix in unsigned-byte lexicographical order.
    [[nodiscard]] std::vector<std::string> autocomplete(std::string_view prefix) const {
        std::vector<std::string> results;
        const Node* start = walk(prefix);
        if (start == nullptr || start->subtree_words == 0) {
            return results;
        }
        results.reserve(start->subtree_words);

        struct Frame {
            const Node* node;
            typename ChildMap::const_iterator next_child;
        };
        std::string current(prefix);
        std::vector<Frame> stack;
        if (start->is_word) {
            results.push_back(current);
        }
        stack.push_back(Frame{start, start->children.cbegin()});

        while (!stack.empty()) {
            Frame& top = stack.back();
            if (top.next_child == top.node->children.cend()) {
                stack.pop_back();
                if (!stack.empty()) {
                    current.pop_back();
                }
                continue;
            }
            const char ch = top.next_child->first;
            const Node* child = top.next_child->second.get();
            ++top.next_child;
            current.push_back(ch);
            if (child->is_word) {
                results.push_back(current);
            }
            stack.push_back(Frame{child, child->children.cbegin()});
        }
        return results;
    }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    void clear() noexcept {
        destroy_tree(std::move(root_));
        size_ = 0;
    }

private:
    struct UnsignedCharLess {
        constexpr bool operator()(char a, char b) const noexcept {
            return static_cast<unsigned char>(a) < static_cast<unsigned char>(b);
        }
    };

    struct Node;
    using ChildMap = std::map<char, std::unique_ptr<Node>, UnsignedCharLess>;

    struct Node {
        ChildMap children;
        std::size_t subtree_words = 0;
        bool is_word = false;
    };

    static void destroy_tree(std::unique_ptr<Node> root) noexcept {
        if (root == nullptr) {
            return;
        }
        std::vector<std::unique_ptr<Node>> stack;
        stack.push_back(std::move(root));
        while (!stack.empty()) {
            std::unique_ptr<Node> curr = std::move(stack.back());
            stack.pop_back();
            for (auto& [ch, child] : curr->children) {
                (void)ch;
                if (child != nullptr) {
                    stack.push_back(std::move(child));
                }
            }
        }
    }

    [[nodiscard]] static std::unique_ptr<Node> clone_tree(const Node* root) {
        if (root == nullptr) {
            return nullptr;
        }
        auto copy_root = std::make_unique<Node>();
        copy_root->subtree_words = root->subtree_words;
        copy_root->is_word = root->is_word;
        std::vector<std::pair<const Node*, Node*>> stack;
        stack.emplace_back(root, copy_root.get());
        while (!stack.empty()) {
            const auto [src, dst] = stack.back();
            stack.pop_back();
            for (const auto& [ch, child] : src->children) {
                auto cloned = std::make_unique<Node>();
                cloned->subtree_words = child->subtree_words;
                cloned->is_word = child->is_word;
                Node* cloned_raw = cloned.get();
                dst->children.emplace(ch, std::move(cloned));
                stack.emplace_back(child.get(), cloned_raw);
            }
        }
        return copy_root;
    }

    [[nodiscard]] const Node* walk(std::string_view prefix) const noexcept {
        if (root_ == nullptr) {
            return nullptr;
        }
        const Node* curr = root_.get();
        for (char c : prefix) {
            auto it = curr->children.find(c);
            if (it == curr->children.end()) {
                return nullptr;
            }
            curr = it->second.get();
        }
        return curr;
    }

    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;
};

} // namespace ds::strings
