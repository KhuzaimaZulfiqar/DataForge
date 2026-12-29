#ifndef DATAFORGE_BINARY_HEAP_H
#define DATAFORGE_BINARY_HEAP_H

// =============================================================================
// Lab 11 (Part B): Min-Heap & Max-Heap
// Role in DataForge: Instant Top-K strongest/riskiest stocks or worst/best
//                    Lahore AQI days in O(n log k) or O(k log n) time.
// Zero-STL Compliance: Built on DynamicArray<T>; no <queue> or std::make_heap.
// =============================================================================

#include <cstddef>
#include <stdexcept>
#include "DynamicArray.h"
#include "BasicSorts.h"

namespace dataforge {

template <typename T, bool IsMaxHeap>
class BinaryHeap {
private:
    DynamicArray<T> data_;

    static bool hasHigherPriority(const T& a, const T& b) {
        if (IsMaxHeap) {
            return b < a; // a > b
        }
        return a < b;     // a < b
    }

    void siftUp(size_t idx) {
        while (idx > 0) {
            size_t parent = (idx - 1) / 2;
            if (hasHigherPriority(data_[idx], data_[parent])) {
                manualSwap(data_[idx], data_[parent]);
                idx = parent;
            } else {
                break;
            }
        }
    }

    void siftDown(size_t idx) {
        size_t n = data_.size();
        while (true) {
            size_t left = 2 * idx + 1;
            size_t right = 2 * idx + 2;
            size_t best = idx;

            if (left < n && hasHigherPriority(data_[left], data_[best])) {
                best = left;
            }
            if (right < n && hasHigherPriority(data_[right], data_[best])) {
                best = right;
            }
            if (best != idx) {
                manualSwap(data_[idx], data_[best]);
                idx = best;
            } else {
                break;
            }
        }
    }

public:
    BinaryHeap() = default;

    // Insert element - O(log n)
    void push(const T& value) {
        data_.pushBack(value);
        siftUp(data_.size() - 1);
    }

    // Pop root element - O(log n)
    bool pop(T& outValue) {
        if (data_.empty()) return false;
        outValue = data_[0];
        data_[0] = data_[data_.size() - 1];
        data_.popBack();
        if (!data_.empty()) {
            siftDown(0);
        }
        return true;
    }

    const T& top() const {
        if (data_.empty()) {
            throw std::underflow_error("BinaryHeap::top on empty heap");
        }
        return data_[0];
    }

    size_t size() const { return data_.size(); }
    bool empty() const { return data_.empty(); }
    void clear() { data_.clear(); }
};

template <typename T>
using MaxHeap = BinaryHeap<T, true>;

template <typename T>
using MinHeap = BinaryHeap<T, false>;

} // namespace dataforge

#endif // DATAFORGE_BINARY_HEAP_H

