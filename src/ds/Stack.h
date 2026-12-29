#ifndef DATAFORGE_STACK_H
#define DATAFORGE_STACK_H

// =============================================================================
// Lab 8: Stacks (Array-Based Resizable Stack & Linked-List Stack)
// Role in DataForge: Powers Infix -> Postfix / Prefix conversion and formula
//                    evaluation in the Expression & What-If Engine.
// Zero-STL Compliance: Manual dynamic array & linked nodes; no <stack>.
// =============================================================================

#include <cstddef>
#include <stdexcept>

namespace dataforge {

// -----------------------------------------------------------------------------
// 1. Array-Based Resizable Stack (Amortized O(1) push, O(1) pop/peek)
// -----------------------------------------------------------------------------
template <typename T>
class ArrayStack {
private:
    T* data_;
    size_t top_;
    size_t capacity_;

    void grow() {
        size_t newCap = (capacity_ == 0) ? 16 : capacity_ * 2;
        T* newData = new T[newCap];
        for (size_t i = 0; i < top_; ++i) {
            newData[i] = data_[i];
        }
        delete[] data_;
        data_ = newData;
        capacity_ = newCap;
    }

public:
    ArrayStack() : data_(nullptr), top_(0), capacity_(0) {}

    ArrayStack(const ArrayStack& other)
        : data_(nullptr), top_(other.top_), capacity_(other.capacity_) {
        if (capacity_ > 0) {
            data_ = new T[capacity_];
            for (size_t i = 0; i < top_; ++i) {
                data_[i] = other.data_[i];
            }
        }
    }

    ArrayStack& operator=(const ArrayStack& other) {
        if (this != &other) {
            T* newData = nullptr;
            if (other.capacity_ > 0) {
                newData = new T[other.capacity_];
                for (size_t i = 0; i < other.top_; ++i) {
                    newData[i] = other.data_[i];
                }
            }
            delete[] data_;
            data_ = newData;
            top_ = other.top_;
            capacity_ = other.capacity_;
        }
        return *this;
    }

    ~ArrayStack() {
        delete[] data_;
    }

    void push(const T& value) {
        if (top_ >= capacity_) grow();
        data_[top_++] = value;
    }

    T pop() {
        if (top_ == 0) {
            throw std::underflow_error("ArrayStack::pop on empty stack");
        }
        return data_[--top_];
    }

    T& peek() {
        if (top_ == 0) {
            throw std::underflow_error("ArrayStack::peek on empty stack");
        }
        return data_[top_ - 1];
    }

    const T& peek() const {
        if (top_ == 0) {
            throw std::underflow_error("ArrayStack::peek on empty stack");
        }
        return data_[top_ - 1];
    }

    bool empty() const { return top_ == 0; }
    size_t size() const { return top_; }
    void clear() { top_ = 0; }
};

// -----------------------------------------------------------------------------
// 2. Linked-List Stack (Guaranteed O(1) push/pop/peek, zero resize spikes)
// -----------------------------------------------------------------------------
template <typename T>
class LinkedStack {
private:
    struct Node {
        T data;
        Node* next;
        Node(const T& val, Node* nxt) : data(val), next(nxt) {}
    };

    Node* head_;
    size_t size_;

public:
    LinkedStack() : head_(nullptr), size_(0) {}

    ~LinkedStack() {
        clear();
    }

    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;

    void push(const T& value) {
        head_ = new Node(value, head_);
        ++size_;
    }

    T pop() {
        if (head_ == nullptr) {
            throw std::underflow_error("LinkedStack::pop on empty stack");
        }
        Node* old = head_;
        T val = old->data;
        head_ = old->next;
        delete old;
        --size_;
        return val;
    }

    T& peek() {
        if (head_ == nullptr) {
            throw std::underflow_error("LinkedStack::peek on empty stack");
        }
        return head_->data;
    }

    const T& peek() const {
        if (head_ == nullptr) {
            throw std::underflow_error("LinkedStack::peek on empty stack");
        }
        return head_->data;
    }

    bool empty() const { return size_ == 0; }
    size_t size() const { return size_; }

    void clear() {
        while (head_ != nullptr) {
            Node* old = head_;
            head_ = head_->next;
            delete old;
        }
        size_ = 0;
    }
};

} // namespace dataforge

#endif // DATAFORGE_STACK_H

