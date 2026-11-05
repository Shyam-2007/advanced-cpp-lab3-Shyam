#include <algorithm>

namespace project {

// ========================= AVLTree =========================

template <typename Key, typename Value, typename Compare>
int AVLTree<Key, Value, Compare>::nodeHeight(const Node* n) {
    // An empty subtree has height 0, so a leaf has height 1.
    return n ? n->height : 0;
}

template <typename Key, typename Value, typename Compare>
int AVLTree<Key, Value, Compare>::balanceFactor(const Node* n) {
    return n ? nodeHeight(n->left) - nodeHeight(n->right) : 0;
}

template <typename Key, typename Value, typename Compare>
void AVLTree<Key, Value, Compare>::destroy(Node* n) {
    // Recursion is safe here: AVL height is O(log n).
    if (!n) {
        return;
    }
    destroy(n->left);
    destroy(n->right);
    delete n;
}

template <typename Key, typename Value, typename Compare>
AVLTree<Key, Value, Compare>::~AVLTree() {
    destroy(root_);
}

template <typename Key, typename Value, typename Compare>
AVLTree<Key, Value, Compare>::AVLTree(AVLTree&& other) noexcept
    : root_(other.root_), size_(other.size_), comp_(std::move(other.comp_)) {
    other.root_ = nullptr;
    other.size_ = 0;
}

template <typename Key, typename Value, typename Compare>
AVLTree<Key, Value, Compare>&
AVLTree<Key, Value, Compare>::operator=(AVLTree&& other) noexcept {
    if (this != &other) {
        destroy(root_);
        root_ = other.root_;
        size_ = other.size_;
        comp_ = std::move(other.comp_);
        other.root_ = nullptr;
        other.size_ = 0;
    }
    return *this;
}

template <typename Key, typename Value, typename Compare>
bool AVLTree<Key, Value, Compare>::empty() const noexcept {
    return size_ == 0;
}

template <typename Key, typename Value, typename Compare>
std::size_t AVLTree<Key, Value, Compare>::size() const noexcept {
    return size_;
}

template <typename Key, typename Value, typename Compare>
int AVLTree<Key, Value, Compare>::height() const noexcept {
    return nodeHeight(root_);
}

template <typename Key, typename Value, typename Compare>
typename AVLTree<Key, Value, Compare>::Node*
AVLTree<Key, Value, Compare>::rotateLeft(Node* x) {
    // Before: x has left subtree A and right child y; y has subtrees B and C.
    // After:  y is on top with left child x and right subtree C; x keeps A and
    //         takes B as its right subtree.
    Node* y = x->right;
    x->right = y->left;
    y->left = x;

    // x is now below y, so its height must be recomputed first.
    x->height = 1 + std::max(nodeHeight(x->left), nodeHeight(x->right));
    y->height = 1 + std::max(nodeHeight(y->left), nodeHeight(y->right));
    return y;
}

template <typename Key, typename Value, typename Compare>
typename AVLTree<Key, Value, Compare>::Node*
AVLTree<Key, Value, Compare>::rotateRight(Node* y) {
    // Before: y has left child x and right subtree C; x has subtrees A and B.
    // After:  x is on top with left subtree A and right child y; y keeps C and
    //         takes B as its left subtree.
    Node* x = y->left;
    y->left = x->right;
    x->right = y;

    y->height = 1 + std::max(nodeHeight(y->left), nodeHeight(y->right));
    x->height = 1 + std::max(nodeHeight(x->left), nodeHeight(x->right));
    return x;
}

template <typename Key, typename Value, typename Compare>
typename AVLTree<Key, Value, Compare>::Node*
AVLTree<Key, Value, Compare>::rebalance(Node* n) {
    if (!n) {
        return nullptr;
    }

    n->height = 1 + std::max(nodeHeight(n->left), nodeHeight(n->right));
    const int balance = balanceFactor(n);

    if (balance > 1) {
        // Left-heavy. A left child leaning right is the LR case; otherwise LL.
        // A left child with balance 0 can only occur after deletion, and a
        // single rotation handles it.
        if (balanceFactor(n->left) < 0) {
            n->left = rotateLeft(n->left);
        }
        return rotateRight(n);
    }

    if (balance < -1) {
        // Right-heavy. A right child leaning left is the RL case; otherwise RR.
        if (balanceFactor(n->right) > 0) {
            n->right = rotateRight(n->right);
        }
        return rotateLeft(n);
    }

    return n;
}

template <typename Key, typename Value, typename Compare>
typename AVLTree<Key, Value, Compare>::Node*
AVLTree<Key, Value, Compare>::insert(Node* n, const Key& key,
                                     const Value& value, bool& inserted) {
    if (!n) {
        inserted = true;
        return new Node(key, value);
    }

    if (comp_(key, n->key)) {
        n->left = insert(n->left, key, value, inserted);
    } else if (comp_(n->key, key)) {
        n->right = insert(n->right, key, value, inserted);
    } else {
        // Duplicate key: update in place. The shape does not change.
        n->value = value;
        return n;
    }

    return rebalance(n);
}

template <typename Key, typename Value, typename Compare>
void AVLTree<Key, Value, Compare>::insert(const Key& key, const Value& value) {
    bool inserted = false;
    root_ = insert(root_, key, value, inserted);
    if (inserted) {
        ++size_;
    }
}

template <typename Key, typename Value, typename Compare>
typename AVLTree<Key, Value, Compare>::Node*
AVLTree<Key, Value, Compare>::minimum(Node* n) {
    while (n && n->left) {
        n = n->left;
    }
    return n;
}

template <typename Key, typename Value, typename Compare>
typename AVLTree<Key, Value, Compare>::Node*
AVLTree<Key, Value, Compare>::erase(Node* n, const Key& key, bool& removed) {
    if (!n) {
        return nullptr;
    }

    if (comp_(key, n->key)) {
        n->left = erase(n->left, key, removed);
    } else if (comp_(n->key, key)) {
        n->right = erase(n->right, key, removed);
    } else if (!n->left || !n->right) {
        // Zero or one child: the child (possibly null) replaces n.
        Node* child = n->left ? n->left : n->right;
        delete n;
        removed = true;
        return child;
    } else {
        // Two children: take the in-order successor's entry, then remove the
        // successor from the right subtree.
        const Node* successor = minimum(n->right);
        n->key = successor->key;
        n->value = successor->value;
        n->right = erase(n->right, n->key, removed);
    }

    // Runs on every node along the search path, because a deletion can require
    // a rebalance at more than one level.
    return rebalance(n);
}

template <typename Key, typename Value, typename Compare>
bool AVLTree<Key, Value, Compare>::erase(const Key& key) {
    bool removed = false;
    root_ = erase(root_, key, removed);
    if (removed) {
        --size_;
    }
    return removed;
}

template <typename Key, typename Value, typename Compare>
const typename AVLTree<Key, Value, Compare>::Node*
AVLTree<Key, Value, Compare>::findNode(const Node* n, const Key& key) const {
    while (n) {
        if (comp_(key, n->key)) {
            n = n->left;
        } else if (comp_(n->key, key)) {
            n = n->right;
        } else {
            return n;
        }
    }
    return nullptr;
}

template <typename Key, typename Value, typename Compare>
bool AVLTree<Key, Value, Compare>::contains(const Key& key) const {
    return findNode(root_, key) != nullptr;
}

template <typename Key, typename Value, typename Compare>
const Value* AVLTree<Key, Value, Compare>::find(const Key& key) const {
    const Node* n = findNode(root_, key);
    return n ? &n->value : nullptr;
}

template <typename Key, typename Value, typename Compare>
void AVLTree<Key, Value, Compare>::inorder(const Node* n,
                                           std::vector<Key>& out) {
    if (!n) {
        return;
    }
    inorder(n->left, out);
    out.push_back(n->key);
    inorder(n->right, out);
}

template <typename Key, typename Value, typename Compare>
std::vector<Key> AVLTree<Key, Value, Compare>::inorder() const {
    std::vector<Key> out;
    out.reserve(size_);
    inorder(root_, out);
    return out;
}

template <typename Key, typename Value, typename Compare>
bool AVLTree<Key, Value, Compare>::validate(const Node* n, const Key* lo,
                                            const Key* hi, int& computedHeight) {
    computedHeight = 0;
    if (!n) {
        return true;
    }

    // validate() is static and so cannot see comp_. Compare is always
    // default-constructed in this class, so a fresh instance orders identically.
    const Compare comp{};
    if ((lo && !comp(*lo, n->key)) || (hi && !comp(n->key, *hi))) {
        return false;
    }

    int leftHeight = 0;
    int rightHeight = 0;
    if (!validate(n->left, lo, &n->key, leftHeight) ||
        !validate(n->right, &n->key, hi, rightHeight)) {
        return false;
    }

    computedHeight = 1 + std::max(leftHeight, rightHeight);
    const int balance = leftHeight - rightHeight;
    return n->height == computedHeight && balance >= -1 && balance <= 1;
}

template <typename Key, typename Value, typename Compare>
bool AVLTree<Key, Value, Compare>::isValidAVL() const {
    int h = 0;
    return validate(root_, nullptr, nullptr, h);
}

// ========================= SplayTree =========================

// A splay tree can legitimately degrade into a chain of n nodes (sorted
// insertions do exactly that), so destroy, inorder and depth walk the tree with
// parent pointers rather than recursing, which could overflow the stack.

template <typename Key, typename Value, typename Compare>
void SplayTree<Key, Value, Compare>::destroy(Node* n) {
    while (n) {
        if (n->left) {
            n = n->left;
        } else if (n->right) {
            n = n->right;
        } else {
            // Leaf: unhook it from its parent, delete it, and step back up.
            Node* parent = n->parent;
            if (parent) {
                if (parent->left == n) {
                    parent->left = nullptr;
                } else {
                    parent->right = nullptr;
                }
            }
            delete n;
            n = parent;
        }
    }
}

template <typename Key, typename Value, typename Compare>
SplayTree<Key, Value, Compare>::~SplayTree() {
    destroy(root_);
}

template <typename Key, typename Value, typename Compare>
SplayTree<Key, Value, Compare>::SplayTree(SplayTree&& other) noexcept
    : root_(other.root_), size_(other.size_), comp_(std::move(other.comp_)) {
    other.root_ = nullptr;
    other.size_ = 0;
}

template <typename Key, typename Value, typename Compare>
SplayTree<Key, Value, Compare>&
SplayTree<Key, Value, Compare>::operator=(SplayTree&& other) noexcept {
    if (this != &other) {
        destroy(root_);
        root_ = other.root_;
        size_ = other.size_;
        comp_ = std::move(other.comp_);
        other.root_ = nullptr;
        other.size_ = 0;
    }
    return *this;
}

template <typename Key, typename Value, typename Compare>
bool SplayTree<Key, Value, Compare>::empty() const noexcept {
    return size_ == 0;
}

template <typename Key, typename Value, typename Compare>
std::size_t SplayTree<Key, Value, Compare>::size() const noexcept {
    return size_;
}

template <typename Key, typename Value, typename Compare>
void SplayTree<Key, Value, Compare>::rotateLeft(Node* x) {
    // x's right child y moves up and x becomes y's left child.
    Node* y = x->right;
    if (!y) {
        return;
    }

    x->right = y->left;
    if (y->left) {
        y->left->parent = x;
    }

    y->parent = x->parent;
    if (!x->parent) {
        root_ = y;
    } else if (x == x->parent->left) {
        x->parent->left = y;
    } else {
        x->parent->right = y;
    }

    y->left = x;
    x->parent = y;
}

template <typename Key, typename Value, typename Compare>
void SplayTree<Key, Value, Compare>::rotateRight(Node* x) {
    // x's left child y moves up and x becomes y's right child.
    Node* y = x->left;
    if (!y) {
        return;
    }

    x->left = y->right;
    if (y->right) {
        y->right->parent = x;
    }

    y->parent = x->parent;
    if (!x->parent) {
        root_ = y;
    } else if (x == x->parent->left) {
        x->parent->left = y;
    } else {
        x->parent->right = y;
    }

    y->right = x;
    x->parent = y;
}

template <typename Key, typename Value, typename Compare>
void SplayTree<Key, Value, Compare>::splay(Node* x) {
    if (!x) {
        return;
    }

    while (x->parent) {
        Node* p = x->parent;
        Node* g = p->parent;

        if (!g) {
            // Zig: p is the root, so one rotation finishes the splay.
            if (x == p->left) {
                rotateRight(p);
            } else {
                rotateLeft(p);
            }
        } else if (x == p->left && p == g->left) {
            // Zig-zig (left-left): rotate the grandparent first. This order is
            // what halves depths along the path and gives the amortized bound.
            rotateRight(g);
            rotateRight(p);
        } else if (x == p->right && p == g->right) {
            // Zig-zig (right-right).
            rotateLeft(g);
            rotateLeft(p);
        } else if (x == p->right && p == g->left) {
            // Zig-zag (left-right): rotate x up through p, then through g.
            rotateLeft(p);
            rotateRight(g);
        } else {
            // Zig-zag (right-left).
            rotateRight(p);
            rotateLeft(g);
        }
    }
}

template <typename Key, typename Value, typename Compare>
typename SplayTree<Key, Value, Compare>::Node*
SplayTree<Key, Value, Compare>::findNode(const Key& key) {
    Node* current = root_;
    Node* last = nullptr;

    while (current) {
        last = current;
        if (comp_(key, current->key)) {
            current = current->left;
        } else if (comp_(current->key, key)) {
            current = current->right;
        } else {
            splay(current);
            return current;
        }
    }

    // A miss still splays the last node reached. Without this, repeated misses
    // on a deep path would never pay for themselves.
    splay(last);
    return nullptr;
}

template <typename Key, typename Value, typename Compare>
bool SplayTree<Key, Value, Compare>::contains(const Key& key) {
    return findNode(key) != nullptr;
}

template <typename Key, typename Value, typename Compare>
const Value* SplayTree<Key, Value, Compare>::find(const Key& key) {
    Node* n = findNode(key);
    return n ? &n->value : nullptr;
}

template <typename Key, typename Value, typename Compare>
void SplayTree<Key, Value, Compare>::insert(const Key& key,
                                            const Value& value) {
    Node* current = root_;
    Node* parent = nullptr;

    while (current) {
        parent = current;
        if (comp_(key, current->key)) {
            current = current->left;
        } else if (comp_(current->key, key)) {
            current = current->right;
        } else {
            // Duplicate key: update the value and count this as an access.
            current->value = value;
            splay(current);
            return;
        }
    }

    Node* node = new Node(key, value);
    node->parent = parent;
    if (!parent) {
        root_ = node;
    } else if (comp_(key, parent->key)) {
        parent->left = node;
    } else {
        parent->right = node;
    }

    ++size_;
    splay(node);
}

template <typename Key, typename Value, typename Compare>
void SplayTree<Key, Value, Compare>::transplant(Node* u, Node* v) {
    if (!u->parent) {
        root_ = v;
    } else if (u == u->parent->left) {
        u->parent->left = v;
    } else {
        u->parent->right = v;
    }

    if (v) {
        v->parent = u->parent;
    }
}

template <typename Key, typename Value, typename Compare>
typename SplayTree<Key, Value, Compare>::Node*
SplayTree<Key, Value, Compare>::subtreeMinimum(Node* n) {
    while (n && n->left) {
        n = n->left;
    }
    return n;
}

template <typename Key, typename Value, typename Compare>
bool SplayTree<Key, Value, Compare>::erase(const Key& key) {
    // On success this leaves the target at the root. On a miss, the last
    // accessed node has been splayed and there is nothing to remove.
    Node* target = findNode(key);
    if (!target) {
        return false;
    }

    Node* leftSubtree = target->left;

    // The right subtree takes over as the whole tree.
    transplant(target, target->right);

    if (leftSubtree) {
        if (root_) {
            // Every left-subtree key is smaller than every remaining key. Once
            // the minimum is splayed to the root it has no left child, so the
            // left subtree can attach there.
            Node* smallest = subtreeMinimum(root_);
            splay(smallest);
            smallest->left = leftSubtree;
            leftSubtree->parent = smallest;
        } else {
            root_ = leftSubtree;
            leftSubtree->parent = nullptr;
        }
    }

    delete target;
    --size_;
    return true;
}

template <typename Key, typename Value, typename Compare>
const Key* SplayTree<Key, Value, Compare>::rootKey() const noexcept {
    return root_ ? &root_->key : nullptr;
}

template <typename Key, typename Value, typename Compare>
void SplayTree<Key, Value, Compare>::inorder(const Node* n,
                                             std::vector<Key>& out) {
    // Start at the smallest key, then repeatedly step to the in-order successor.
    while (n && n->left) {
        n = n->left;
    }

    while (n) {
        out.push_back(n->key);

        if (n->right) {
            n = n->right;
            while (n->left) {
                n = n->left;
            }
        } else {
            // Climb until we arrive from a left child; that parent is next.
            const Node* child = n;
            n = n->parent;
            while (n && child == n->right) {
                child = n;
                n = n->parent;
            }
        }
    }
}

template <typename Key, typename Value, typename Compare>
std::vector<Key> SplayTree<Key, Value, Compare>::inorder() const {
    std::vector<Key> out;
    out.reserve(size_);
    inorder(root_, out);
    return out;
}

template <typename Key, typename Value, typename Compare>
std::size_t SplayTree<Key, Value, Compare>::depth(const Node* n) {
    // Height in nodes: 0 for an empty tree, 1 for a singleton. The walk visits
    // every node and uses `previous` to tell which way it arrived.
    std::size_t deepest = 0;
    std::size_t level = 0;
    const Node* previous = nullptr;

    if (n) {
        level = 1;
    }

    while (n) {
        deepest = std::max(deepest, level);

        const Node* next = nullptr;
        if (previous == n->parent) {
            // Arrived from above: go left, otherwise right, otherwise back up.
            next = n->left ? n->left : (n->right ? n->right : n->parent);
        } else if (previous == n->left) {
            // Finished the left subtree: go right, otherwise back up.
            next = n->right ? n->right : n->parent;
        } else {
            // Finished the right subtree: go back up.
            next = n->parent;
        }

        level = (next == n->parent) ? level - 1 : level + 1;
        previous = n;
        n = next;
    }

    return deepest;
}

template <typename Key, typename Value, typename Compare>
std::size_t SplayTree<Key, Value, Compare>::depth() const noexcept {
    return depth(root_);
}

} // namespace project
