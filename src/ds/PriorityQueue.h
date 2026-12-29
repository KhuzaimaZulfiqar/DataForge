#ifndef DATAFORGE_PRIORITY_QUEUE_H
#define DATAFORGE_PRIORITY_QUEUE_H

// =============================================================================
// Lab 9 (Part B): Priority Queue (Max-Priority Dispatch Queue)
// Role in DataForge: Dispatches critical Stock volatility/risk alerts and
//                    severe Lahore AQI smog alerts in highest-severity order.
// Time Complexity: Enqueue O(log n), DequeueMax O(log n), Peek O(1)
// Zero-STL Compliance: Built on DynamicArray<T>; no <queue>.
// =============================================================================

#include <cstddef>
#include <stdexcept>
#include "DynamicArray.h"
#include "BasicSorts.h"

namespace dataforge {

template <typename T>
class PriorityQueue {
private:
    DynamicArray<T> heap_;

    void siftUp(size_t idx) {
        while (idx > 0) {
            size_t parent = (idx - 1) / 2;
            if (heap_[parent] < heap_[idx]) {
                manualSwap(heap_[parent], heap_[idx]);
                idx = parent;
            } else {
                break;
            }
        }
    }

    void siftDown(size_t idx) {
        size_t n = heap_.size();
        while (true) {
            size_t left = 2 * idx + 1;
            size_t right = 2 * idx + 2;
            size_t largest = idx;

            if (left < n && heap_[largest] < heap_[left]) {
                largest = left;
            }
            if (right < n && heap_[largest] < heap_[right]) {
                largest = right;
            }
            if (largest != idx) {
                manualSwap(heap_[idx], heap_[largest]);
                idx = largest;
            } else {
                break;
            }
        }
    }

public:
    PriorityQueue() = default;

    // Insert with priority - O(log n)
    void enqueue(const T& item) {
        heap_.pushBack(item);
        siftUp(heap_.size() - 1);
    }

    // Extract highest-priority item - O(log n)
    bool dequeue(T& outItem) {
        if (heap_.empty()) return false;
        outItem = heap_[0];
        heap_[0] = heap_[heap_.size() - 1];
        heap_.popBack();
        if (!heap_.empty()) {
            siftDown(0);
        }
        return true;
    }

    const T& peek() const {
        if (heap_.empty()) {
            throw std::underflow_error("PriorityQueue::peek on empty queue");
        }
        return heap_[0];
    }

    bool empty() const { return heap_.empty(); }
    size_t size() const { return heap_.size(); }
    void clear() { heap_.clear(); }
};

} // namespace dataforge

#endif // DATAFORGE_PRIORITY_QUEUE_H

