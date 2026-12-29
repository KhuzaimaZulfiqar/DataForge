#ifndef DATAFORGE_CIRCULAR_QUEUE_H
#define DATAFORGE_CIRCULAR_QUEUE_H

// =============================================================================
// Lab 9 (Part A): Array-Based Circular Queue
// Role in DataForge: Streams incoming CSV rows / telemetry packets in fixed
//                    memory using wrap-around modulo arithmetic (O(1) enqueue
//                    and O(1) dequeue).
// Zero-STL Compliance: Manual fixed-capacity ring buffer; no <queue>.
// =============================================================================

#include <cstddef>
#include <stdexcept>

namespace dataforge {

template <typename T>
class CircularQueue {
private:
    T* buffer_;
    size_t capacity_;
    size_t front_;
    size_t rear_;
    size_t count_;

public:
    explicit CircularQueue(size_t capacity = 64)
        : buffer_(nullptr), capacity_(capacity > 0 ? capacity : 1),
          front_(0), rear_(0), count_(0) {
        buffer_ = new T[capacity_];
    }

    ~CircularQueue() {
        delete[] buffer_;
    }

    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;

    // Enqueue element at rear - O(1)
    bool enqueue(const T& item) {
        if (isFull()) return false;
        buffer_[rear_] = item;
        rear_ = (rear_ + 1) % capacity_;
        ++count_;
        return true;
    }

    // Overwrite oldest element when streaming buffer is full - O(1)
    void enqueueOverwrite(const T& item) {
        if (isFull()) {
            front_ = (front_ + 1) % capacity_;
            --count_;
        }
        enqueue(item);
    }

    // Dequeue element from front - O(1)
    bool dequeue(T& outItem) {
        if (isEmpty()) return false;
        outItem = buffer_[front_];
        front_ = (front_ + 1) % capacity_;
        --count_;
        return true;
    }

    const T& peekFront() const {
        if (isEmpty()) {
            throw std::underflow_error("CircularQueue::peekFront on empty queue");
        }
        return buffer_[front_];
    }

    bool isEmpty() const { return count_ == 0; }
    bool isFull() const { return count_ == capacity_; }
    size_t size() const { return count_; }
    size_t capacity() const { return capacity_; }

    void clear() {
        front_ = rear_ = count_ = 0;
    }
};

} // namespace dataforge

#endif // DATAFORGE_CIRCULAR_QUEUE_H

