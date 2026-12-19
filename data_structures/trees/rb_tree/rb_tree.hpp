#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <queue>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace ds::trees {

// Self-balancing Red-Black Tree using RAII std::unique_ptr ownership with nullptr black leaves.
// Guarantees worst-case O(log n) insert, remove, and lookup (height <= 2 * log2(n + 1)).
template <typename T, typename Compare = std::less<T>>
class RBTree {
public:
    enum class Color : std::uint8_t { Red, Black };

    RBTree() = default;
    explicit RBTree(Compare comp) : comp_(std::move(comp)) {}

    RBTree(const RBTree& other)
        : root_(clone_node(other.root_.get(), nullptr)), size_(other.size_), comp_(other.comp_) {}

    RBTree& operator=(const RBTree& other) {
        if (this != &other) {
            RBTree copy(other);
            swap(copy);
        }
        return *this;
    }

    RBTree(RBTree&& other) noexcept(std::is_nothrow_move_constructible_v<Compare>)
        : root_(std::move(other.root_)), size_(other.size_), comp_(std::move(other.comp_)) {
        other.size_ = 0;
    }

    RBTree& operator=(RBTree&& other) noexcept(std::is_nothrow_move_assignable_v<Compare>) {
        if (this != &other) {
            clear();
            root_ = std::move(other.root_);
            size_ = other.size_;
            comp_ = std::move(other.comp_);
            other.size_ = 0;
        }
        return *this;
    }

    ~RBTree() noexcept { clear(); }

    void swap(RBTree& other) noexcept(std::is_nothrow_swappable_v<Compare>) {
        using std::swap;
        swap(root_, other.root_);
        swap(size_, other.size_);
        swap(comp_, other.comp_);
    }

    bool insert(const T& value) {
        Node* parent = nullptr;
        Node* curr = root_.get();
        while (curr != nullptr) {
            parent = curr;
            if (comp_(value, curr->value)) {
                curr = curr->left.get();
            } else if (comp_(curr->value, value)) {
                curr = curr->right.get();
            } else {
                return false; // duplicate ignored
            }
        }

        auto node = std::make_unique<Node>(value, Color::Red, parent);
        Node* z = node.get();
        if (parent == nullptr) {
            root_ = std::move(node);
        } else if (comp_(value, parent->value)) {
            parent->left = std::move(node);
        } else {
            parent->right = std::move(node);
        }

        ++size_;
        insert_fixup(z);
        return true;
    }

    bool remove(const T& value) {
        Node* z = find_node(value);
        if (z == nullptr) {
            return false;
        }

        Color y_original_color = z->color;
        Node* x = nullptr;
        Node* x_parent = nullptr;
        std::unique_ptr<Node> removed_owner;

        if (z->left == nullptr) {
            x_parent = z->parent;
            std::unique_ptr<Node> child = std::move(z->right);
            x = child.get();
            removed_owner = transplant(z, std::move(child));
        } else if (z->right == nullptr) {
            x_parent = z->parent;
            std::unique_ptr<Node> child = std::move(z->left);
            x = child.get();
            removed_owner = transplant(z, std::move(child));
        } else {
            Node* y = leftmost(z->right.get());
            y_original_color = y->color;
            x = y->right.get();

            if (y->parent == z) {
                x_parent = y;
                std::unique_ptr<Node> y_owned = std::move(z->right);
                y_owned->left = std::move(z->left);
                y_owned->left->parent = y;
                y_owned->color = z->color;
                removed_owner = transplant(z, std::move(y_owned));
            } else {
                x_parent = y->parent;
                std::unique_ptr<Node> y_right = std::move(y->right);
                std::unique_ptr<Node> y_owned = transplant(y, std::move(y_right));
                y_owned->right = std::move(z->right);
                y_owned->right->parent = y;
                y_owned->left = std::move(z->left);
                y_owned->left->parent = y;
                y_owned->color = z->color;
                removed_owner = transplant(z, std::move(y_owned));
            }
        }

        --size_;
        if (y_original_color == Color::Black) {
            remove_fixup(x, x_parent);
        }
        return true;
    }

    [[nodiscard]] bool contains(const T& value) const { return find_node(value) != nullptr; }

    [[nodiscard]] const T& min() const {
        if (root_ == nullptr) {
            throw std::out_of_range("RBTree::min: tree is empty");
        }
        return leftmost(root_.get())->value;
    }

    [[nodiscard]] const T& max() const {
        if (root_ == nullptr) {
            throw std::out_of_range("RBTree::max: tree is empty");
        }
        const Node* curr = root_.get();
        while (curr->right != nullptr) {
            curr = curr->right.get();
        }
        return curr->value;
    }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    [[nodiscard]] int black_height() const noexcept {
        int bh = 0;
        const Node* curr = root_.get();
        while (curr != nullptr) {
            if (curr->color == Color::Black) {
                ++bh;
            }
            curr = curr->left.get();
        }
        return bh;
    }

    void clear() noexcept {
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
            if (curr->left != nullptr) q.push(curr->left.get());
            if (curr->right != nullptr) q.push(curr->right.get());
        }
        return out;
    }

    // Verifies all 5 Red-Black invariants, parent-pointer consistency, BST order, and exact size.
    [[nodiscard]] bool verify_invariants() const {
        if (root_ == nullptr) {
            return size_ == 0;
        }
        if (root_->color != Color::Black || root_->parent != nullptr) {
            return false;
        }
        std::size_t counted = 0;
        const auto [ok, bh] = verify_node(root_.get(), nullptr, nullptr, nullptr, counted);
        (void)bh;
        return ok && counted == size_;
    }

private:
    struct Node {
        T value;
        Color color = Color::Red;
        Node* parent = nullptr;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;

        Node(const T& v, Color c, Node* p) : value(v), color(c), parent(p) {}
    };

    [[nodiscard]] static bool is_red(const Node* n) noexcept {
        return n != nullptr && n->color == Color::Red;
    }

    [[nodiscard]] static bool is_black(const Node* n) noexcept {
        return n == nullptr || n->color == Color::Black;
    }

    [[nodiscard]] static Node* leftmost(Node* n) noexcept {
        while (n->left != nullptr) {
            n = n->left.get();
        }
        return n;
    }

    [[nodiscard]] static const Node* leftmost(const Node* n) noexcept {
        while (n->left != nullptr) {
            n = n->left.get();
        }
        return n;
    }

    [[nodiscard]] static std::unique_ptr<Node> clone_node(const Node* n, Node* parent) {
        if (n == nullptr) {
            return nullptr;
        }
        auto copy = std::make_unique<Node>(n->value, n->color, parent);
        copy->left = clone_node(n->left.get(), copy.get());
        copy->right = clone_node(n->right.get(), copy.get());
        return copy;
    }

    [[nodiscard]] Node* find_node(const T& value) const {
        Node* curr = root_.get();
        while (curr != nullptr) {
            if (comp_(value, curr->value)) {
                curr = curr->left.get();
            } else if (comp_(curr->value, value)) {
                curr = curr->right.get();
            } else {
                return curr;
            }
        }
        return nullptr;
    }

    [[nodiscard]] std::unique_ptr<Node>& owner_slot(Node* n) noexcept {
        if (n->parent == nullptr) {
            return root_;
        }
        return (n == n->parent->left.get()) ? n->parent->left : n->parent->right;
    }

    [[nodiscard]] std::unique_ptr<Node> transplant(Node* u, std::unique_ptr<Node> v) noexcept {
        std::unique_ptr<Node>& slot = owner_slot(u);
        if (v != nullptr) {
            v->parent = u->parent;
        }
        std::unique_ptr<Node> old = std::move(slot);
        slot = std::move(v);
        return old;
    }

    void rotate_left(Node* x) noexcept {
        std::unique_ptr<Node>& x_slot = owner_slot(x);
        std::unique_ptr<Node> y = std::move(x->right);
        Node* y_raw = y.get();

        x->right = std::move(y_raw->left);
        if (x->right != nullptr) {
            x->right->parent = x;
        }
        y_raw->parent = x->parent;
        std::unique_ptr<Node> x_owned = std::move(x_slot);
        x_owned->parent = y_raw;
        y_raw->left = std::move(x_owned);
        x_slot = std::move(y);
    }

    void rotate_right(Node* y) noexcept {
        std::unique_ptr<Node>& y_slot = owner_slot(y);
        std::unique_ptr<Node> x = std::move(y->left);
        Node* x_raw = x.get();

        y->left = std::move(x_raw->right);
        if (y->left != nullptr) {
            y->left->parent = y;
        }
        x_raw->parent = y->parent;
        std::unique_ptr<Node> y_owned = std::move(y_slot);
        y_owned->parent = x_raw;
        x_raw->right = std::move(y_owned);
        y_slot = std::move(x);
    }

    void insert_fixup(Node* z) noexcept {
        while (z->parent != nullptr && z->parent->color == Color::Red) {
            Node* p = z->parent;
            Node* gp = p->parent;
            if (p == gp->left.get()) {
                Node* uncle = gp->right.get();
                if (is_red(uncle)) {
                    p->color = Color::Black;
                    uncle->color = Color::Black;
                    gp->color = Color::Red;
                    z = gp;
                } else {
                    if (z == p->right.get()) {
                        z = p;
                        rotate_left(z);
                        p = z->parent;
                        gp = p->parent;
                    }
                    p->color = Color::Black;
                    gp->color = Color::Red;
                    rotate_right(gp);
                }
            } else {
                Node* uncle = gp->left.get();
                if (is_red(uncle)) {
                    p->color = Color::Black;
                    uncle->color = Color::Black;
                    gp->color = Color::Red;
                    z = gp;
                } else {
                    if (z == p->left.get()) {
                        z = p;
                        rotate_right(z);
                        p = z->parent;
                        gp = p->parent;
                    }
                    p->color = Color::Black;
                    gp->color = Color::Red;
                    rotate_left(gp);
                }
            }
        }
        root_->color = Color::Black;
    }

    void remove_fixup(Node* x, Node* parent) noexcept {
        while (x != root_.get() && is_black(x)) {
            if (x == parent->left.get()) {
                Node* w = parent->right.get();
                if (is_red(w)) {
                    w->color = Color::Black;
                    parent->color = Color::Red;
                    rotate_left(parent);
                    w = parent->right.get();
                }
                if (w == nullptr) {
                    x = parent;
                    parent = x->parent;
                } else if (is_black(w->left.get()) && is_black(w->right.get())) {
                    w->color = Color::Red;
                    x = parent;
                    parent = x->parent;
                } else {
                    if (is_black(w->right.get())) {
                        if (w->left != nullptr) {
                            w->left->color = Color::Black;
                        }
                        w->color = Color::Red;
                        rotate_right(w);
                        w = parent->right.get();
                    }
                    w->color = parent->color;
                    parent->color = Color::Black;
                    if (w->right != nullptr) {
                        w->right->color = Color::Black;
                    }
                    rotate_left(parent);
                    x = root_.get();
                    break;
                }
            } else {
                Node* w = parent->left.get();
                if (is_red(w)) {
                    w->color = Color::Black;
                    parent->color = Color::Red;
                    rotate_right(parent);
                    w = parent->left.get();
                }
                if (w == nullptr) {
                    x = parent;
                    parent = x->parent;
                } else if (is_black(w->right.get()) && is_black(w->left.get())) {
                    w->color = Color::Red;
                    x = parent;
                    parent = x->parent;
                } else {
                    if (is_black(w->left.get())) {
                        if (w->right != nullptr) {
                            w->right->color = Color::Black;
                        }
                        w->color = Color::Red;
                        rotate_left(w);
                        w = parent->left.get();
                    }
                    w->color = parent->color;
                    parent->color = Color::Black;
                    if (w->left != nullptr) {
                        w->left->color = Color::Black;
                    }
                    rotate_right(parent);
                    x = root_.get();
                    break;
                }
            }
        }
        if (x != nullptr) {
            x->color = Color::Black;
        }
    }

    static void collect_inorder(const Node* n, std::vector<T>& out) {
        if (n == nullptr) return;
        collect_inorder(n->left.get(), out);
        out.push_back(n->value);
        collect_inorder(n->right.get(), out);
    }

    [[nodiscard]] std::pair<bool, int> verify_node(
        const Node* n, const Node* expected_parent, const T* lo, const T* hi, std::size_t& count) const {
        if (n == nullptr) {
            return {true, 1}; // nullptr leaves count as black height 1
        }
        if (n->parent != expected_parent) {
            return {false, 0};
        }
        if (lo != nullptr && !comp_(*lo, n->value)) {
            return {false, 0};
        }
        if (hi != nullptr && !comp_(n->value, *hi)) {
            return {false, 0};
        }
        if (n->color == Color::Red && (is_red(n->left.get()) || is_red(n->right.get()))) {
            return {false, 0};
        }
        ++count;
        const auto [ok_l, bhl] = verify_node(n->left.get(), n, lo, &n->value, count);
        const auto [ok_r, bhr] = verify_node(n->right.get(), n, &n->value, hi, count);
        if (!ok_l || !ok_r || bhl != bhr) {
            return {false, 0};
        }
        return {true, bhl + (n->color == Color::Black ? 1 : 0)};
    }

    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;
    Compare comp_{};
};

} // namespace ds::trees
