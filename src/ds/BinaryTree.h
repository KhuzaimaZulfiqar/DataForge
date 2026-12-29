#ifndef DATAFORGE_BINARY_TREE_H
#define DATAFORGE_BINARY_TREE_H

// =============================================================================
// Lab 10: Binary Tree & Traversals (In-Order, Pre-Order, Post-Order + Min/Max)
// Role in DataForge: Rule-based signal classifier tree mapping risk/AQI score
//                    thresholds to actionable classifications (e.g., LOW_RISK,
//                    MODERATE, ELEVATED, CRITICAL_ALERT) with full traversal
//                    inspection and min/max risk node search.
// Zero-STL Compliance: Manual binary tree nodes with recursive cleanup.
// =============================================================================

#include <string>
#include "DynamicArray.h"

namespace dataforge {

struct SignalRule {
    double threshold;
    std::string signalLabel;
    std::string recommendation;

    SignalRule() : threshold(0.0), signalLabel(""), recommendation("") {}
    SignalRule(double t, const std::string& lbl, const std::string& rec)
        : threshold(t), signalLabel(lbl), recommendation(rec) {}
};

class SignalClassifierTree {
public:
    struct Node {
        SignalRule rule;
        Node* left;
        Node* right;

        explicit Node(const SignalRule& r) : rule(r), left(nullptr), right(nullptr) {}
    };

private:
    Node* root_;
    size_t nodeCount_;

    Node* insertNode(Node* node, const SignalRule& rule) {
        if (node == nullptr) {
            ++nodeCount_;
            return new Node(rule);
        }
        if (rule.threshold < node->rule.threshold) {
            node->left = insertNode(node->left, rule);
        } else if (rule.threshold > node->rule.threshold) {
            node->right = insertNode(node->right, rule);
        } else {
            node->rule = rule; // Update existing threshold rule
        }
        return node;
    }

    void destroy(Node* node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    void inOrderHelper(Node* node, DynamicArray<SignalRule>& out) const {
        if (node == nullptr) return;
        inOrderHelper(node->left, out);
        out.pushBack(node->rule);
        inOrderHelper(node->right, out);
    }

    void preOrderHelper(Node* node, DynamicArray<SignalRule>& out) const {
        if (node == nullptr) return;
        out.pushBack(node->rule);
        preOrderHelper(node->left, out);
        preOrderHelper(node->right, out);
    }

    void postOrderHelper(Node* node, DynamicArray<SignalRule>& out) const {
        if (node == nullptr) return;
        postOrderHelper(node->left, out);
        postOrderHelper(node->right, out);
        out.pushBack(node->rule);
    }

public:
    SignalClassifierTree() : root_(nullptr), nodeCount_(0) {}

    ~SignalClassifierTree() {
        clear();
    }

    SignalClassifierTree(const SignalClassifierTree&) = delete;
    SignalClassifierTree& operator=(const SignalClassifierTree&) = delete;

    // Insert rule threshold - O(h)
    void insertRule(double threshold, const std::string& label, const std::string& recommendation) {
        root_ = insertNode(root_, SignalRule(threshold, label, recommendation));
    }

    // Classify a numeric risk/AQI value by finding the highest threshold <= value - O(h)
    SignalRule classify(double value) const {
        Node* curr = root_;
        Node* bestMatch = nullptr;
        while (curr != nullptr) {
            if (value >= curr->rule.threshold) {
                bestMatch = curr;
                curr = curr->right;
            } else {
                curr = curr->left;
            }
        }
        if (bestMatch != nullptr) {
            return bestMatch->rule;
        }
        if (root_ != nullptr) {
            return findMinRiskRule();
        }
        return SignalRule(0.0, "UNCLASSIFIED", "No rules configured");
    }

    // Minimum threshold node (leftmost) - O(h)
    SignalRule findMinRiskRule() const {
        if (root_ == nullptr) return SignalRule();
        Node* curr = root_;
        while (curr->left != nullptr) curr = curr->left;
        return curr->rule;
    }

    // Maximum threshold node (rightmost) - O(h)
    SignalRule findMaxRiskRule() const {
        if (root_ == nullptr) return SignalRule();
        Node* curr = root_;
        while (curr->right != nullptr) curr = curr->right;
        return curr->rule;
    }

    DynamicArray<SignalRule> inOrder() const {
        DynamicArray<SignalRule> out;
        inOrderHelper(root_, out);
        return out;
    }

    DynamicArray<SignalRule> preOrder() const {
        DynamicArray<SignalRule> out;
        preOrderHelper(root_, out);
        return out;
    }

    DynamicArray<SignalRule> postOrder() const {
        DynamicArray<SignalRule> out;
        postOrderHelper(root_, out);
        return out;
    }

    size_t size() const { return nodeCount_; }
    bool empty() const { return nodeCount_ == 0; }

    void clear() {
        destroy(root_);
        root_ = nullptr;
        nodeCount_ = 0;
    }
};

} // namespace dataforge

#endif // DATAFORGE_BINARY_TREE_H

