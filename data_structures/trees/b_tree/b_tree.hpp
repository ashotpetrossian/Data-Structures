#pragma once

#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <queue>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace ds::trees {

// Balanced multi-way B-Tree (CLRS minimum degree t >= 2) using RAII std::unique_ptr nodes
// and exact-sized key/child vectors (zero stale keys or out-of-bounds buffer indexing).
// Every non-root node holds [t - 1, 2t - 1] keys; all leaves share the exact same depth.
// Time: O(t * log_t n) insert / remove / search; Space: O(n).
template <typename T, typename Compare = std::less<T>>
class BTree {
public:
    explicit BTree(std::size_t min_degree = 2, Compare comp = Compare{})
        : t_(min_degree), comp_(std::move(comp)) {
        if (t_ < 2 || t_ > std::numeric_limits<std::size_t>::max() / 2) {
            throw std::invalid_argument("BTree: minimum degree t must be >= 2 and fit 2*t - 1");
        }
    }

    BTree(const BTree& other)
        : root_(clone_node(other.root_.get())),
          t_(other.t_),
          size_(other.size_),
          comp_(other.comp_) {}

    BTree& operator=(const BTree& other) {
        if (this != &other) {
            BTree copy(other);
            swap(copy);
        }
        return *this;
    }

    BTree(BTree&& other) noexcept(std::is_nothrow_move_constructible_v<Compare>)
        : root_(std::move(other.root_)),
          t_(other.t_),
          size_(other.size_),
          comp_(std::move(other.comp_)) {
        other.size_ = 0;
    }

    BTree& operator=(BTree&& other) noexcept(std::is_nothrow_move_assignable_v<Compare>) {
        if (this != &other) {
            root_ = std::move(other.root_);
            t_ = other.t_;
            size_ = other.size_;
            comp_ = std::move(other.comp_);
            other.size_ = 0;
        }
        return *this;
    }

    ~BTree() noexcept = default;

    void swap(BTree& other) noexcept(std::is_nothrow_swappable_v<Compare>) {
        using std::swap;
        swap(root_, other.root_);
        swap(t_, other.t_);
        swap(size_, other.size_);
        swap(comp_, other.comp_);
    }

    [[nodiscard]] bool contains(const T& key) const {
        const Node* curr = root_.get();
        while (curr != nullptr) {
            std::size_t i = 0;
            while (i < curr->keys.size() && comp_(curr->keys[i], key)) {
                ++i;
            }
            if (i < curr->keys.size() && !comp_(key, curr->keys[i])) {
                return true;
            }
            if (curr->leaf) {
                return false;
            }
            curr = curr->children[i].get();
        }
        return false;
    }

    bool insert(const T& key) {
        if (contains(key)) {
            return false;
        }
        if (root_ == nullptr) {
            root_ = std::make_unique<Node>(true);
            root_->keys.push_back(key);
            size_ = 1;
            return true;
        }
        if (root_->keys.size() == max_keys()) {
            auto new_root = std::make_unique<Node>(false);
            new_root->children.push_back(std::move(root_));
            split_child(new_root.get(), 0);
            root_ = std::move(new_root);
        }
        insert_non_full(root_.get(), key);
        ++size_;
        return true;
    }

    bool remove(const T& key) {
        if (root_ == nullptr || !contains(key)) {
            return false;
        }
        remove_from_node(root_.get(), key);
        if (root_->keys.empty()) {
            root_ = root_->leaf ? nullptr : std::move(root_->children[0]);
        }
        --size_;
        return true;
    }

    [[nodiscard]] std::size_t min_degree() const noexcept { return t_; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    [[nodiscard]] std::size_t height() const noexcept {
        std::size_t h = 0;
        const Node* curr = root_.get();
        while (curr != nullptr) {
            ++h;
            curr = curr->leaf ? nullptr : curr->children[0].get();
        }
        return h;
    }

    void clear() noexcept {
        root_.reset();
        size_ = 0;
    }

    [[nodiscard]] std::vector<T> inorder() const {
        std::vector<T> out;
        out.reserve(size_);
        collect_inorder(root_.get(), out);
        return out;
    }

    [[nodiscard]] std::vector<std::vector<T>> level_order_nodes() const {
        std::vector<std::vector<T>> out;
        if (root_ == nullptr) {
            return out;
        }
        std::queue<const Node*> q;
        q.push(root_.get());
        while (!q.empty()) {
            const Node* curr = q.front();
            q.pop();
            out.push_back(curr->keys);
            if (!curr->leaf) {
                for (const auto& child : curr->children) {
                    q.push(child.get());
                }
            }
        }
        return out;
    }

    // Verifies all B-Tree invariants: node capacities, uniform leaf depth, sorted keys, exact size.
    [[nodiscard]] bool verify_invariants() const {
        if (t_ < 2) {
            return false;
        }
        if (root_ == nullptr) {
            return size_ == 0;
        }
        std::size_t counted = 0;
        std::size_t leaf_depth = 0;
        bool has_leaf_depth = false;
        const bool ok = verify_node(
            root_.get(), true, 0, nullptr, nullptr, counted, leaf_depth, has_leaf_depth);
        return ok && counted == size_;
    }

private:
    struct Node {
        bool leaf = true;
        std::vector<T> keys;
        std::vector<std::unique_ptr<Node>> children;

        explicit Node(bool is_leaf) : leaf(is_leaf) {}
    };

    [[nodiscard]] std::size_t max_keys() const noexcept { return 2 * t_ - 1; }

    [[nodiscard]] static std::unique_ptr<Node> clone_node(const Node* n) {
        if (n == nullptr) {
            return nullptr;
        }
        auto copy = std::make_unique<Node>(n->leaf);
        copy->keys = n->keys;
        copy->children.reserve(n->children.size());
        for (const auto& ch : n->children) {
            copy->children.push_back(clone_node(ch.get()));
        }
        return copy;
    }

    void split_child(Node* parent, std::size_t idx) {
        Node* y = parent->children[idx].get();
        auto z = std::make_unique<Node>(y->leaf);
        T median = std::move(y->keys[t_ - 1]);

        z->keys.reserve(t_ - 1);
        for (std::size_t j = t_; j < y->keys.size(); ++j) {
            z->keys.push_back(std::move(y->keys[j]));
        }
        y->keys.erase(y->keys.begin() + static_cast<std::ptrdiff_t>(t_ - 1), y->keys.end());

        if (!y->leaf) {
            z->children.reserve(t_);
            for (std::size_t j = t_; j < y->children.size(); ++j) {
                z->children.push_back(std::move(y->children[j]));
            }
            y->children.erase(y->children.begin() + static_cast<std::ptrdiff_t>(t_), y->children.end());
        }

        parent->children.insert(
            parent->children.begin() + static_cast<std::ptrdiff_t>(idx + 1), std::move(z));
        parent->keys.insert(
            parent->keys.begin() + static_cast<std::ptrdiff_t>(idx), std::move(median));
    }

    void insert_non_full(Node* node, const T& key) {
        if (node->leaf) {
            auto it = node->keys.begin();
            while (it != node->keys.end() && comp_(*it, key)) {
                ++it;
            }
            node->keys.insert(it, key);
            return;
        }

        std::size_t idx = 0;
        while (idx < node->keys.size() && comp_(node->keys[idx], key)) {
            ++idx;
        }
        if (node->children[idx]->keys.size() == max_keys()) {
            split_child(node, idx);
            if (comp_(node->keys[idx], key)) {
                ++idx;
            }
        }
        insert_non_full(node->children[idx].get(), key);
    }

    [[nodiscard]] static const T& get_predecessor(const Node* node) noexcept {
        const Node* curr = node;
        while (!curr->leaf) {
            curr = curr->children.back().get();
        }
        return curr->keys.back();
    }

    [[nodiscard]] static const T& get_successor(const Node* node) noexcept {
        const Node* curr = node;
        while (!curr->leaf) {
            curr = curr->children.front().get();
        }
        return curr->keys.front();
    }

    void borrow_from_prev(Node* node, std::size_t idx) {
        Node* child = node->children[idx].get();
        Node* sibling = node->children[idx - 1].get();

        child->keys.insert(child->keys.begin(), std::move(node->keys[idx - 1]));
        if (!child->leaf) {
            child->children.insert(child->children.begin(), std::move(sibling->children.back()));
            sibling->children.pop_back();
        }
        node->keys[idx - 1] = std::move(sibling->keys.back());
        sibling->keys.pop_back();
    }

    void borrow_from_next(Node* node, std::size_t idx) {
        Node* child = node->children[idx].get();
        Node* sibling = node->children[idx + 1].get();

        child->keys.push_back(std::move(node->keys[idx]));
        if (!child->leaf) {
            child->children.push_back(std::move(sibling->children.front()));
            sibling->children.erase(sibling->children.begin());
        }
        node->keys[idx] = std::move(sibling->keys.front());
        sibling->keys.erase(sibling->keys.begin());
    }

    void merge_children(Node* node, std::size_t idx) {
        Node* left = node->children[idx].get();
        std::unique_ptr<Node> right = std::move(node->children[idx + 1]);

        left->keys.push_back(std::move(node->keys[idx]));
        for (auto& k : right->keys) {
            left->keys.push_back(std::move(k));
        }
        if (!left->leaf) {
            for (auto& ch : right->children) {
                left->children.push_back(std::move(ch));
            }
        }
        node->keys.erase(node->keys.begin() + static_cast<std::ptrdiff_t>(idx));
        node->children.erase(node->children.begin() + static_cast<std::ptrdiff_t>(idx + 1));
    }

    void fill_child(Node* node, std::size_t idx) {
        if (idx > 0 && node->children[idx - 1]->keys.size() >= t_) {
            borrow_from_prev(node, idx);
        } else if (idx + 1 < node->children.size() && node->children[idx + 1]->keys.size() >= t_) {
            borrow_from_next(node, idx);
        } else if (idx + 1 < node->children.size()) {
            merge_children(node, idx);
        } else {
            merge_children(node, idx - 1);
        }
    }

    void remove_from_node(Node* node, const T& key) {
        std::size_t idx = 0;
        while (idx < node->keys.size() && comp_(node->keys[idx], key)) {
            ++idx;
        }

        if (idx < node->keys.size() && !comp_(key, node->keys[idx])) {
            if (node->leaf) {
                node->keys.erase(node->keys.begin() + static_cast<std::ptrdiff_t>(idx));
                return;
            }
            if (node->children[idx]->keys.size() >= t_) {
                T pred = get_predecessor(node->children[idx].get());
                node->keys[idx] = pred;
                remove_from_node(node->children[idx].get(), pred);
            } else if (node->children[idx + 1]->keys.size() >= t_) {
                T succ = get_successor(node->children[idx + 1].get());
                node->keys[idx] = succ;
                remove_from_node(node->children[idx + 1].get(), succ);
            } else {
                merge_children(node, idx);
                remove_from_node(node->children[idx].get(), key);
            }
            return;
        }

        if (node->leaf) {
            return;
        }

        const bool was_last = (idx == node->keys.size());
        if (node->children[idx]->keys.size() < t_) {
            fill_child(node, idx);
        }
        if (was_last && idx > node->keys.size()) {
            remove_from_node(node->children[idx - 1].get(), key);
        } else {
            remove_from_node(node->children[idx].get(), key);
        }
    }

    static void collect_inorder(const Node* n, std::vector<T>& out) {
        if (n == nullptr) return;
        for (std::size_t i = 0; i < n->keys.size(); ++i) {
            if (!n->leaf) collect_inorder(n->children[i].get(), out);
            out.push_back(n->keys[i]);
        }
        if (!n->leaf) collect_inorder(n->children.back().get(), out);
    }

    [[nodiscard]] bool verify_node(
        const Node* n,
        bool is_root,
        std::size_t depth,
        const T* lo,
        const T* hi,
        std::size_t& counted,
        std::size_t& leaf_depth,
        bool& has_leaf_depth) const {
        if (n->keys.size() > max_keys()) {
            return false;
        }
        if (is_root) {
            if (n->keys.empty()) return false;
        } else {
            if (n->keys.size() < t_ - 1) return false;
        }
        for (std::size_t i = 0; i < n->keys.size(); ++i) {
            if (lo != nullptr && !comp_(*lo, n->keys[i])) return false;
            if (hi != nullptr && !comp_(n->keys[i], *hi)) return false;
            if (i > 0 && !comp_(n->keys[i - 1], n->keys[i])) return false;
        }
        counted += n->keys.size();

        if (n->leaf) {
            if (!n->children.empty()) return false;
            if (!has_leaf_depth) {
                leaf_depth = depth;
                has_leaf_depth = true;
            } else if (depth != leaf_depth) {
                return false;
            }
            return true;
        }

        if (n->children.size() != n->keys.size() + 1) {
            return false;
        }
        for (std::size_t i = 0; i < n->children.size(); ++i) {
            if (n->children[i] == nullptr) return false;
            const T* child_lo = (i == 0) ? lo : &n->keys[i - 1];
            const T* child_hi = (i == n->keys.size()) ? hi : &n->keys[i];
            if (!verify_node(
                    n->children[i].get(), false, depth + 1, child_lo, child_hi,
                    counted, leaf_depth, has_leaf_depth)) {
                return false;
            }
        }
        return true;
    }

    std::unique_ptr<Node> root_;
    std::size_t t_ = 2;
    std::size_t size_ = 0;
    Compare comp_{};
};

} // namespace ds::trees
