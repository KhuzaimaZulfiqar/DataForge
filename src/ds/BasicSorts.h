#ifndef DATAFORGE_BASIC_SORTS_H
#define DATAFORGE_BASIC_SORTS_H

// =============================================================================
// Lab 3: Basic Sorting Algorithms — Bubble, Insertion & Selection Sort
// Role in DataForge: Benchmarked in live RACE mode on datasets and nearly-sorted
//                    time-series slices to demonstrate O(n^2) vs O(n log n).
// Zero-STL Compliance: Pure manual loops & swap; no <algorithm>.
// =============================================================================

#include <cstddef>
#include "DynamicArray.h"

namespace dataforge {

struct SortTelemetry {
    size_t comparisons;
    size_t swaps;

    SortTelemetry() : comparisons(0), swaps(0) {}
};

template <typename T>
inline void manualSwap(T& a, T& b) {
    T tmp = a;
    a = b;
    b = tmp;
}

// Verify sorted order - O(n)
template <typename T>
bool isSortedAscending(const DynamicArray<T>& arr) {
    for (size_t i = 1; i < arr.size(); ++i) {
        if (arr[i] < arr[i - 1]) return false;
    }
    return true;
}

// -----------------------------------------------------------------------------
// Bubble Sort (with early-exit optimization for nearly-sorted arrays)
// Time Complexity: Best O(n), Average/Worst O(n^2) | Space: O(1)
// -----------------------------------------------------------------------------
template <typename T>
SortTelemetry bubbleSort(DynamicArray<T>& arr) {
    SortTelemetry stats;
    size_t n = arr.size();
    if (n < 2) return stats;

    for (size_t i = 0; i < n - 1; ++i) {
        bool swapped = false;
        for (size_t j = 0; j < n - 1 - i; ++j) {
            ++stats.comparisons;
            if (arr[j + 1] < arr[j]) {
                manualSwap(arr[j], arr[j + 1]);
                ++stats.swaps;
                swapped = true;
            }
        }
        if (!swapped) break;
    }
    return stats;
}

// -----------------------------------------------------------------------------
// Insertion Sort (optimal for small or nearly-sorted time-series slices)
// Time Complexity: Best O(n), Average/Worst O(n^2) | Space: O(1)
// -----------------------------------------------------------------------------
template <typename T>
SortTelemetry insertionSort(DynamicArray<T>& arr) {
    SortTelemetry stats;
    size_t n = arr.size();
    if (n < 2) return stats;

    for (size_t i = 1; i < n; ++i) {
        T key = arr[i];
        size_t j = i;
        while (j > 0) {
            ++stats.comparisons;
            if (key < arr[j - 1]) {
                arr[j] = arr[j - 1];
                ++stats.swaps;
                --j;
            } else {
                break;
            }
        }
        arr[j] = key;
    }
    return stats;
}

// -----------------------------------------------------------------------------
// Selection Sort (minimizes total swaps to at most n - 1)
// Time Complexity: Best/Average/Worst O(n^2) | Space: O(1)
// -----------------------------------------------------------------------------
template <typename T>
SortTelemetry selectionSort(DynamicArray<T>& arr) {
    SortTelemetry stats;
    size_t n = arr.size();
    if (n < 2) return stats;

    for (size_t i = 0; i < n - 1; ++i) {
        size_t minIdx = i;
        for (size_t j = i + 1; j < n; ++j) {
            ++stats.comparisons;
            if (arr[j] < arr[minIdx]) {
                minIdx = j;
            }
        }
        if (minIdx != i) {
            manualSwap(arr[i], arr[minIdx]);
            ++stats.swaps;
        }
    }
    return stats;
}

} // namespace dataforge

#endif // DATAFORGE_BASIC_SORTS_H

