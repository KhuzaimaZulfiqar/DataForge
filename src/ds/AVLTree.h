#ifndef DATAFORGE_AVL_TREE_H
#define DATAFORGE_AVL_TREE_H

// =============================================================================
// Lab 11 (Part A): Self-Balancing AVL Tree
// Role in DataForge: High-speed O(log n) index supporting range queries
//                    [low, high] on Stock prices/scores or Lahore AQI values,
//                    with live X-Ray counters for LL, RR, RL, and LR rotations.
// Zero-STL Compliance: Manual balanced BST nodes; no <map> or <set>.
// =============================================================================

#include <cstddef>
#include "DynamicArray.h"

namespace dataforge {

struct AVLRotationStats {
    size_t llRotations;
    size_t rrRotations;
    size_t lrRotations;
    size_t rlRotations;

    AVLRotationStats()
        : llRotations(0), rrRotations(0), lrRotations(0), rlRotations(0) {}

    size_t total() const {
        return llRotations + rrRotations + lrRotations + rlRotations;
    }
};

template <typename KeyT, typename ValT>
struct KeyValueEntry {
    KeyT key;
    ValT value;

    KeyValueEntry() : key(KeyT()), value(ValT()) {}
    KeyValueEntry(const KeyT& k, const ValT& v) : key(k), value(v) {}
};

template <typename KeyT, typename ValT>
class AVLTree {
private:
    struct Node {
        KeyT key;
        DynamicArray<ValT> values; // Supports duplicate numeric keys cleanly
        int height;
        Node* left;
        Node* right;

        Node(const KeyT& k, const ValT& v)
            : key(k), height(1), left(nullptr), right(nullptr) {
            values.pushBack(v);
        }
    };

    Node* root_;
    size_t entryCount_;
    AVLRotationStats rotations_;

    static int nodeHeight(Node* n) {
        return (n != nullptr) ? n->height : 0;
    }

    static int maxInt(int a, int b) {
        return (a > b) ? a : b;
    }

    static int balanceFactor(Node* n) {
        return (n != nullptr) ? (nodeHeight(n->left) - nodeHeight(n->right)) : 0;
    }

    static void updateHeight(Node* n) {
        if (n != nullptr) {
            n->height = 1 + maxInt(nodeHeight(n->left), nodeHeight(n->right));
        }
    }

    // Right Rotation (handles LL imbalance)
    Node* rotateRight(Node* y) {
        Node* x = y->left;
        Node* T2 = x->right;
        x->right = y;
        y->left = T2;
        updateHeight(y);
        updateHeight(x);
        return x;
    }

    // Left Rotation (handles RR imbalance)
    Node* rotateLeft(Node* x) {
        Node* y = x->right;
        Node* T2 = y->left;
        y->left = x;
        x->right = T2;
        updateHeight(x);
        updateHeight(y);
        return y;
    }

    Node* insertNode(Node* node, const KeyT& key, const ValT& value) {
        if (node == nullptr) {
            ++entryCount_;
            return new Node(key, value);
        }

        if (key < node->key) {
            node->left = insertNode(node->left, key, value);
        } else if (node->key < key) {
            node->right = insertNode(node->right, key, value);
        } else {
            node->values.pushBack(value);
            ++entryCount_;
            return node;
        }

        updateHeight(node);
        int bf = balanceFactor(node);

        // LL Case
        if (bf > 1 && key < node->left->key) {
            ++rotations_.llRotations;
            return rotateRight(node);
        }
        // RR Case
        if (bf < -1 && node->right->key < key) {
            ++rotations_.rrRotations;
            return rotateLeft(node);
        }
        // LR Case
        if (bf > 1 && node->left->key < key) {
            ++rotations_.lrRotations;
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        // RL Case
        if (bf < -1 && key < node->right->key) {
            ++rotations_.rlRotations;
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;
    }

    void rangeQueryHelper(Node* node, const KeyT& low, const KeyT& high,
                          DynamicArray<KeyValueEntry<KeyT, ValT>>& out) const {
        if (node == nullptr) return;
        if (low < node->key) {
            rangeQueryHelper(node->left, low, high, out);
        }
        if (!(node->key < low) && !(high < node->key)) {
            for (size_t i = 0; i < node->values.size(); ++i) {
                out.pushBack(KeyValueEntry<KeyT, ValT>(node->key, node->values[i]));
            }
        }
        if (node->key < high) {
            rangeQueryHelper(node->right, low, high, out);
        }
    }

    bool verifyBalancedHelper(Node* node) const {
        if (node == nullptr) return true;
        int bf = balanceFactor(node);
        if (bf < -1 || bf > 1) return false;
        return verifyBalancedHelper(node->left) && verifyBalancedHelper(node->right);
    }

    void destroy(Node* node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    AVLTree() : root_(nullptr), entryCount_(0) {}

    ~AVLTree() {
        clear();
    }

    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    // Insert key-value pair - O(log n)
    void insert(const KeyT& key, const ValT& value) {
        root_ = insertNode(root_, key, value);
    }

    // Range query [low, high] - O(log n + k) where k = matched results
    DynamicArray<KeyValueEntry<KeyT, ValT>> rangeQuery(const KeyT& low, const KeyT& high) const {
        DynamicArray<KeyValueEntry<KeyT, ValT>> results;
        rangeQueryHelper(root_, low, high, results);
        return results;
    }

    int height() const { return nodeHeight(root_); }
    size_t size() const { return entryCount_; }
    bool empty() const { return entryCount_ == 0; }
    bool isBalanced() const { return verifyBalancedHelper(root_); }
    AVLRotationStats getRotationStats() const { return rotations_; }

    void clear() {
        destroy(root_);
        root_ = nullptr;
        entryCount_ = 0;
        rotations_ = AVLRotationStats();
    }
};

} // namespace dataforge

#endif // DATAFORGE_AVL_TREE_H

