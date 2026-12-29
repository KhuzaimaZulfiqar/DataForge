#ifndef DATAFORGE_DOUBLY_LINKED_LIST_H
#define DATAFORGE_DOUBLY_LINKED_LIST_H

// =============================================================================
// Lab 6: Doubly Linked List
// Role in DataForge: Powers instant UNDO / REDO dataset history by maintaining
//                    bidirectional prev/next pointers across saved states.
//                    When a new mutation occurs after an undo, future redo
//                    branches are cleanly pruned.
// Zero-STL Compliance: Manual doubly-linked nodes; no <list>.
// =============================================================================

#include <cstddef>
#include <string>
#include <stdexcept>

namespace dataforge {

template <typename T>
class DoublyLinkedListHistory {
public:
    struct Node {
        std::string label;
        T state;
        Node* prev;
        Node* next;

        Node(const std::string& lbl, const T& st)
            : label(lbl), state(st), prev(nullptr), next(nullptr) {}
    };

private:
    Node* head_;
    Node* tail_;
    Node* current_;
    size_t size_;
    size_t maxStates_;

    void pruneAfter(Node* node) {
        if (node == nullptr) return;
        Node* curr = node->next;
        while (curr != nullptr) {
            Node* nxt = curr->next;
            delete curr;
            --size_;
            curr = nxt;
        }
        node->next = nullptr;
        tail_ = node;
    }

public:
    explicit DoublyLinkedListHistory(size_t maxHistory = 25)
        : head_(nullptr), tail_(nullptr), current_(nullptr),
          size_(0), maxStates_(maxHistory > 0 ? maxHistory : 1) {}

    ~DoublyLinkedListHistory() {
        clear();
    }

    // Non-copyable to avoid unintended heavy dataset duplications
    DoublyLinkedListHistory(const DoublyLinkedListHistory&) = delete;
    DoublyLinkedListHistory& operator=(const DoublyLinkedListHistory&) = delete;

    // Push a new state at current cursor (prunes redo branch if any) - O(1) amortized
    void pushState(const std::string& label, const T& state) {
        if (current_ != nullptr && current_->next != nullptr) {
            pruneAfter(current_);
        }

        Node* node = new Node(label, state);
        if (head_ == nullptr) {
            head_ = tail_ = current_ = node;
            size_ = 1;
        } else {
            node->prev = current_;
            current_->next = node;
            current_ = node;
            tail_ = node;
            ++size_;
        }

        // Evict oldest state if exceeding max history window
        while (size_ > maxStates_ && head_ != current_) {
            Node* oldHead = head_;
            head_ = head_->next;
            if (head_ != nullptr) head_->prev = nullptr;
            delete oldHead;
            --size_;
        }
    }

    bool canUndo() const {
        return current_ != nullptr && current_->prev != nullptr;
    }

    bool canRedo() const {
        return current_ != nullptr && current_->next != nullptr;
    }

    // Move backward one state - O(1)
    bool undo(T& outState, std::string& outLabel) {
        if (!canUndo()) return false;
        current_ = current_->prev;
        outState = current_->state;
        outLabel = current_->label;
        return true;
    }

    // Move forward one state - O(1)
    bool redo(T& outState, std::string& outLabel) {
        if (!canRedo()) return false;
        current_ = current_->next;
        outState = current_->state;
        outLabel = current_->label;
        return true;
    }

    std::string currentLabel() const {
        return (current_ != nullptr) ? current_->label : "None";
    }

    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    // Traverse full timeline from head to tail - O(n)
    template <typename Visitor>
    void traverseTimeline(Visitor visit) const {
        Node* curr = head_;
        size_t idx = 0;
        while (curr != nullptr) {
            visit(idx, curr->label, curr == current_);
            curr = curr->next;
            ++idx;
        }
    }

    void clear() {
        Node* curr = head_;
        while (curr != nullptr) {
            Node* nxt = curr->next;
            delete curr;
            curr = nxt;
        }
        head_ = tail_ = current_ = nullptr;
        size_ = 0;
    }
};

} // namespace dataforge

#endif // DATAFORGE_DOUBLY_LINKED_LIST_H

