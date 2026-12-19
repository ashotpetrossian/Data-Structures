#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <queue>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace ds::trees {

// Self-balancing AVL Binary Search Tree maintaining |height(left) - height(right)| <= 1
// at every node via cached subtree heights and O(1) LL/RR/LR/RL rotations.
// Time: O(log n) insert / remove / contains / min / max; Space: O(n).
template <typename T, typename Compare = std::less<T>>
class AVLTree {
public:
    AVLTree() = default;
    explicit AVLTree(Compare comp) : comp_(std::move(comp)) {}

    AVLTree(const AVLTree& other)
        : root_(clone_node(other.root_.get())), size_(other.size_), comp_(other.comp_) {}

    AVLTree& operator=(const AVLTree& other) {
        if (this != &other) {
            AVLTree copy(other);
            swap(copy);
        }
        return *this;
    }

    AVLTree(AVLTree&& other) noexcept(std::is_nothrow_move_constructible_v<Compare>)
        : root_(std::move(other.root_)), size_(other.size_), comp_(std::move(other.comp_)) {
        other.size_ = 0;
    }

    AVLTree& operator=(AVLTree&& other) noexcept(std::is_nothrow_move_assignable_v<Compare>) {
        if (this != &other) {
            clear();
            root_ = std::move(other.root_);
            size_ = other.size_;
            comp_ = std::move(other.comp_);
            other.size_ = 0;
        }
        return *this;
    }

    ~AVLTree() noexcept { clear(); }

    void swap(AVLTree& other) noexcept(std::is_nothrow_swappable_v<Compare>) {
        using std::swap;
        swap(root_, other.root_);
        swap(size_, other.size_);
        swap(comp_, other.comp_);
    }

    // Inserts value if not already present; returns true if inserted, false if duplicate.
    bool insert(const T& value) {
        bool inserted = false;
        root_ = insert_node(std::move(root_), value, inserted);
        if (inserted) {
            ++size_;
        }
        return inserted;
    }

    // Removes value if present; returns true if removed, false otherwise.
    bool remove(const T& value) {
        bool removed = false;
        root_ = remove_node(std::move(root_), value, removed);
        if (removed) {
            --size_;
        }
        return removed;
    }

    [[nodiscard]] bool contains(const T& value) const {
        const Node* curr = root_.get();
        while (curr != nullptr) {
            if (comp_(value, curr->value)) {
                curr = curr->left.get();
            } else if (comp_(curr->value, value)) {
                curr = curr->right.get();
            } else {
                return true;
            }
        }
        return false;
    }

    [[nodiscard]] const T& min() const {
        if (root_ == nullptr) {
            throw std::out_of_range("AVLTree::min: tree is empty");
        }
        return leftmost(root_.get())->value;
    }

    [[nodiscard]] const T& max() const {
        if (root_ == nullptr) {
            throw std::out_of_range("AVLTree::max: tree is empty");
        }
        const Node* curr = root_.get();
        while (curr->right != nullptr) {
            curr = curr->right.get();
        }
        return curr->value;
    }

    [[nodiscard]] int height() const noexcept { return node_height(root_.get()); }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    void clear() noexcept {
        // Iterative teardown avoids deep call-stack recursion.
        std::unique_ptr<Node> curr = std::move(root_);
        while (curr != nullptr) {
            if (curr->left != nullptr) {
                std::unique_ptr<Node> left = std::move(curr->left);
                curr->left = std::move(left->right);
                left->right = std::move(curr);
                curr = std::move(left);
            } else {
                curr = std::move(curr->right);
            }
        }
        size_ = 0;
    }

    [[nodiscard]] std::vector<T> inorder() const {
        std::vector<T> out;
        out.reserve(size_);
        collect_inorder(root_.get(), out);
        return out;
    }

    [[nodiscard]] std::vector<T> preorder() const {
        std::vector<T> out;
        out.reserve(size_);
        collect_preorder(root_.get(), out);
        return out;
    }

    [[nodiscard]] std::vector<T> postorder() const {
        std::vector<T> out;
        out.reserve(size_);
        collect_postorder(root_.get(), out);
        return out;
    }

    [[nodiscard]] std::vector<T> level_order() const {
        std::vector<T> out;
        out.reserve(size_);
        if (root_ == nullptr) {
            return out;
        }
        std::queue<const Node*> q;
        q.push(root_.get());
        while (!q.empty()) {
            const Node* curr = q.front();
            q.pop();
            out.push_back(curr->value);
            if (curr->left != nullptr) {
                q.push(curr->left.get());
            }
            if (curr->right != nullptr) {
                q.push(curr->right.get());
            }
        }
        return out;
    }

    // Verifies strict BST ordering, exact cached heights, |BF| <= 1, and exact size.
    [[nodiscard]] bool verify_invariants() const {
        std::size_t counted = 0;
        const auto res = verify_node(root_.get(), nullptr, nullptr, counted);
        return res.first && counted == size_;
    }

private:
    struct Node {
        T value;
        int height = 1;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;

        explicit Node(const T& v) : value(v) {}
    };

    [[nodiscard]] static int node_height(const Node* n) noexcept {
        return n == nullptr ? 0 : n->height;
    }

    static void update_height(Node* n) noexcept {
        n->height = 1 + std::max(node_height(n->left.get()), node_height(n->right.get()));
    }

    [[nodiscard]] static int balance_factor(const Node* n) noexcept {
        return n == nullptr ? 0 : node_height(n->left.get()) - node_height(n->right.get());
    }

    [[nodiscard]] static const Node* leftmost(const Node* n) noexcept {
        while (n->left != nullptr) {
            n = n->left.get();
        }
        return n;
    }

    [[nodiscard]] static std::unique_ptr<Node> clone_node(const Node* n) {
        if (n == nullptr) {
            return nullptr;
        }
        auto copy = std::make_unique<Node>(n->value);
        copy->height = n->height;
        copy->left = clone_node(n->left.get());
        copy->right = clone_node(n->right.get());
        return copy;
    }

    [[nodiscard]] static std::unique_ptr<Node> rotate_right(std::unique_ptr<Node> y) noexcept {
        std::unique_ptr<Node> x = std::move(y->left);
        y->left = std::move(x->right);
        update_height(y.get());
        x->right = std::move(y);
        update_height(x.get());
        return x;
    }

    [[nodiscard]] static std::unique_ptr<Node> rotate_left(std::unique_ptr<Node> x) noexcept {
        std::unique_ptr<Node> y = std::move(x->right);
        x->right = std::move(y->left);
        update_height(x.get());
        y->left = std::move(x);
        update_height(y.get());
        return y;
    }

    [[nodiscard]] static std::unique_ptr<Node> rebalance(std::unique_ptr<Node> node) noexcept {
        update_height(node.get());
        const int bf = balance_factor(node.get());
        if (bf > 1) {
            if (balance_factor(node->left.get()) < 0) {
                node->left = rotate_left(std::move(node->left));
            }
            return rotate_right(std::move(node));
        }
        if (bf < -1) {
            if (balance_factor(node->right.get()) > 0) {
                node->right = rotate_right(std::move(node->right));
            }
            return rotate_left(std::move(node));
        }
        return node;
    }

    [[nodiscard]] std::unique_ptr<Node> insert_node(
        std::unique_ptr<Node> node, const T& value, bool& inserted) {
        if (node == nullptr) {
            inserted = true;
            return std::make_unique<Node>(value);
        }
        if (comp_(value, node->value)) {
            node->left = insert_node(std::move(node->left), value, inserted);
        } else if (comp_(node->value, value)) {
            node->right = insert_node(std::move(node->right), value, inserted);
        } else {
            return node; // duplicate ignored
        }
        return inserted ? rebalance(std::move(node)) : std::move(node);
    }

    [[nodiscard]] static std::unique_ptr<Node> extract_min(
        std::unique_ptr<Node> node, std::unique_ptr<Node>& extracted) noexcept {
        if (node->left == nullptr) {
            std::unique_ptr<Node> right_child = std::move(node->right);
            extracted = std::move(node);
            return right_child;
        }
        node->left = extract_min(std::move(node->left), extracted);
        return rebalance(std::move(node));
    }

    [[nodiscard]] std::unique_ptr<Node> remove_node(
        std::unique_ptr<Node> node, const T& value, bool& removed) {
        if (node == nullptr) {
            return nullptr;
        }
        if (comp_(value, node->value)) {
            node->left = remove_node(std::move(node->left), value, removed);
        } else if (comp_(node->value, value)) {
            node->right = remove_node(std::move(node->right), value, removed);
        } else {
            removed = true;
            if (node->left == nullptr) {
                return std::move(node->right);
            }
            if (node->right == nullptr) {
                return std::move(node->left);
            }
            std::unique_ptr<Node> succ;
            std::unique_ptr<Node> new_right = extract_min(std::move(node->right), succ);
            succ->left = std::move(node->left);
            succ->right = std::move(new_right);
            return rebalance(std::move(succ));
        }
        return removed ? rebalance(std::move(node)) : std::move(node);
    }

    static void collect_inorder(const Node* n, std::vector<T>& out) {
        if (n == nullptr) return;
        collect_inorder(n->left.get(), out);
        out.push_back(n->value);
        collect_inorder(n->right.get(), out);
    }

    static void collect_preorder(const Node* n, std::vector<T>& out) {
        if (n == nullptr) return;
        out.push_back(n->value);
        collect_preorder(n->left.get(), out);
        collect_preorder(n->right.get(), out);
    }

    static void collect_postorder(const Node* n, std::vector<T>& out) {
        if (n == nullptr) return;
        collect_postorder(n->left.get(), out);
        collect_postorder(n->right.get(), out);
        out.push_back(n->value);
    }

    [[nodiscard]] std::pair<bool, int> verify_node(
        const Node* n, const T* lo, const T* hi, std::size_t& count) const {
        if (n == nullptr) {
            return {true, 0};
        }
        if (lo != nullptr && !comp_(*lo, n->value)) {
            return {false, 0};
        }
        if (hi != nullptr && !comp_(n->value, *hi)) {
            return {false, 0};
        }
        ++count;
        const auto [ok_l, hl] = verify_node(n->left.get(), lo, &n->value, count);
        const auto [ok_r, hr] = verify_node(n->right.get(), &n->value, hi, count);
        if (!ok_l || !ok_r) {
            return {false, 0};
        }
        const int expected_h = 1 + std::max(hl, hr);
        if (n->height != expected_h || (hl - hr) > 1 || (hl - hr) < -1) {
            return {false, 0};
        }
        return {true, expected_h};
    }

    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;
    Compare comp_{};
};

} // namespace ds::trees
