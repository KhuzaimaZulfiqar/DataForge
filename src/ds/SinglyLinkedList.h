#ifndef DATAFORGE_SINGLY_LINKED_LIST_H
#define DATAFORGE_SINGLY_LINKED_LIST_H

// =============================================================================
// Lab 5: Singly Linked List
// Role in DataForge: Sequential AUTOFIX ETL pipeline chaining insert, delete,
//                    and traverse cleaning steps (e.g., Deduplicate -> Impute
//                    Nulls -> Clip Outliers -> Mask Sensitive Columns).
// Zero-STL Compliance: Manual pointer nodes with explicit memory cleanup.
// =============================================================================

#include <cstddef>
#include <stdexcept>

namespace dataforge {

template <typename T>
class SinglyLinkedList {
public:
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& val) : data(val), next(nullptr) {}
    };

private:
    Node* head_;
    Node* tail_;
    size_t size_;

public:
    SinglyLinkedList() : head_(nullptr), tail_(nullptr), size_(0) {}

    // Copy constructor (Deep copy) - O(n)
    SinglyLinkedList(const SinglyLinkedList& other)
        : head_(nullptr), tail_(nullptr), size_(0) {
        Node* curr = other.head_;
        while (curr != nullptr) {
            pushBack(curr->data);
            curr = curr->next;
        }
    }

    SinglyLinkedList& operator=(const SinglyLinkedList& other) {
        if (this != &other) {
            clear();
            Node* curr = other.head_;
            while (curr != nullptr) {
                pushBack(curr->data);
                curr = curr->next;
            }
        }
        return *this;
    }

    ~SinglyLinkedList() {
        clear();
    }

    // Insert at front - O(1)
    void pushFront(const T& value) {
        Node* node = new Node(value);
        node->next = head_;
        head_ = node;
        if (tail_ == nullptr) {
            tail_ = node;
        }
        ++size_;
    }

    // Insert at back (append ETL stage) - O(1)
    void pushBack(const T& value) {
        Node* node = new Node(value);
        if (tail_ == nullptr) {
            head_ = tail_ = node;
        } else {
            tail_->next = node;
            tail_ = node;
        }
        ++size_;
    }

    // Delete from front - O(1)
    bool popFront() {
        if (head_ == nullptr) return false;
        Node* temp = head_;
        head_ = head_->next;
        if (head_ == nullptr) tail_ = nullptr;
        delete temp;
        --size_;
        return true;
    }

    // Delete first occurrence of value - O(n)
    bool removeValue(const T& target) {
        Node* curr = head_;
        Node* prev = nullptr;
        while (curr != nullptr) {
            if (curr->data == target) {
                if (prev == nullptr) {
                    head_ = curr->next;
                } else {
                    prev->next = curr->next;
                }
                if (curr == tail_) {
                    tail_ = prev;
                }
                delete curr;
                --size_;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }
        return false;
    }

    // Delete at specific 0-based index - O(n)
    bool removeAt(size_t index) {
        if (index >= size_) return false;
        if (index == 0) return popFront();
        Node* prev = head_;
        for (size_t i = 0; i + 1 < index; ++i) {
            prev = prev->next;
        }
        Node* target = prev->next;
        prev->next = target->next;
        if (target == tail_) {
            tail_ = prev;
        }
        delete target;
        --size_;
        return true;
    }

    // Traverse and invoke visitor callable - O(n)
    template <typename Visitor>
    void traverse(Visitor visit) const {
        Node* curr = head_;
        size_t idx = 0;
        while (curr != nullptr) {
            visit(idx, curr->data);
            curr = curr->next;
            ++idx;
        }
    }

    Node* head() const { return head_; }
    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    void clear() {
        Node* curr = head_;
        while (curr != nullptr) {
            Node* nextNode = curr->next;
            delete curr;
            curr = nextNode;
        }
        head_ = tail_ = nullptr;
        size_ = 0;
    }
};

} // namespace dataforge

#endif // DATAFORGE_SINGLY_LINKED_LIST_H

