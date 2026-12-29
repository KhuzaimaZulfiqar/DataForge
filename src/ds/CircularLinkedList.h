#ifndef DATAFORGE_CIRCULAR_LINKED_LIST_H
#define DATAFORGE_CIRCULAR_LINKED_LIST_H

// =============================================================================
// Lab 7: Circular Linked List
// Role in DataForge: Fixed-size sliding/rolling window buffer for continuous
//                    add, update, search, and moving averages on stock prices
//                    or Lahore AQI time-series streams.
// Zero-STL Compliance: Manual circular singly-linked ring with tail pointer.
// =============================================================================

#include <cstddef>
#include <string>
#include <cmath>

namespace dataforge {

struct WindowEntry {
    std::string label;
    double value;

    WindowEntry() : label(""), value(0.0) {}
    WindowEntry(const std::string& lbl, double val) : label(lbl), value(val) {}
};

class CircularWindowList {
public:
    struct Node {
        WindowEntry entry;
        Node* next;
        explicit Node(const WindowEntry& e) : entry(e), next(nullptr) {}
    };

private:
    Node* tail_;        // tail_->next is always head (oldest entry in window)
    size_t size_;
    size_t maxWindow_;

public:
    explicit CircularWindowList(size_t windowCapacity = 5)
        : tail_(nullptr), size_(0),
          maxWindow_(windowCapacity > 0 ? windowCapacity : 1) {}

    ~CircularWindowList() {
        clear();
    }

    CircularWindowList(const CircularWindowList&) = delete;
    CircularWindowList& operator=(const CircularWindowList&) = delete;

    // Add entry to sliding window: if full, overwrites oldest node in O(1)!
    void push(const std::string& label, double value) {
        if (size_ < maxWindow_) {
            Node* node = new Node(WindowEntry(label, value));
            if (tail_ == nullptr) {
                node->next = node;
                tail_ = node;
            } else {
                node->next = tail_->next;
                tail_->next = node;
                tail_ = node;
            }
            ++size_;
        } else {
            // Ring is full: reuse head (oldest node) and advance tail_ -> O(1)
            Node* oldest = tail_->next;
            oldest->entry.label = label;
            oldest->entry.value = value;
            tail_ = oldest;
        }
    }

    // Update first node matching label - O(k) where k = window size
    bool updateByLabel(const std::string& label, double newValue) {
        if (tail_ == nullptr) return false;
        Node* curr = tail_->next;
        for (size_t i = 0; i < size_; ++i) {
            if (curr->entry.label == label) {
                curr->entry.value = newValue;
                return true;
            }
            curr = curr->next;
        }
        return false;
    }

    // Search for label in rolling window - O(k)
    bool searchByLabel(const std::string& label, double& outValue) const {
        if (tail_ == nullptr) return false;
        Node* curr = tail_->next;
        for (size_t i = 0; i < size_; ++i) {
            if (curr->entry.label == label) {
                outValue = curr->entry.value;
                return true;
            }
            curr = curr->next;
        }
        return false;
    }

    // Compute moving average across current circular ring - O(k)
    double movingAverage() const {
        if (size_ == 0 || tail_ == nullptr) return 0.0;
        double sum = 0.0;
        Node* curr = tail_->next;
        for (size_t i = 0; i < size_; ++i) {
            sum += curr->entry.value;
            curr = curr->next;
        }
        return sum / static_cast<double>(size_);
    }

    // Compute rolling min and max - O(k)
    void minMax(double& outMin, double& outMax) const {
        if (size_ == 0 || tail_ == nullptr) {
            outMin = outMax = 0.0;
            return;
        }
        Node* curr = tail_->next;
        outMin = outMax = curr->entry.value;
        for (size_t i = 0; i < size_; ++i) {
            if (curr->entry.value < outMin) outMin = curr->entry.value;
            if (curr->entry.value > outMax) outMax = curr->entry.value;
            curr = curr->next;
        }
    }

    // Traverse from oldest (head) to newest (tail) - O(k)
    template <typename Visitor>
    void traverse(Visitor visit) const {
        if (tail_ == nullptr) return;
        Node* curr = tail_->next;
        for (size_t i = 0; i < size_; ++i) {
            visit(i, curr->entry);
            curr = curr->next;
        }
    }

    size_t size() const { return size_; }
    size_t capacity() const { return maxWindow_; }
    bool empty() const { return size_ == 0; }

    void clear() {
        if (tail_ == nullptr) return;
        Node* head = tail_->next;
        tail_->next = nullptr; // Break cycle before freeing
        Node* curr = head;
        while (curr != nullptr) {
            Node* nxt = curr->next;
            delete curr;
            curr = nxt;
        }
        tail_ = nullptr;
        size_ = 0;
    }
};

} // namespace dataforge

#endif // DATAFORGE_CIRCULAR_LINKED_LIST_H

