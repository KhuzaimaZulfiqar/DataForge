#ifndef DATAFORGE_ADVANCED_SORTS_H
#define DATAFORGE_ADVANCED_SORTS_H

// =============================================================================
// Lab 4: Merge Sort, Quick Sort & Mid-Element Analytics
// Role in DataForge: High-speed O(n log n) dataset sorting, mid-element median
//                    calculation, quartile (Q1/Q3) computation, and IQR outlier
//                    detection for Data Doctor.
// Zero-STL Compliance: Pure recursive divide-and-conquer with manual buffers.
// =============================================================================

#include <cstddef>
#include "DynamicArray.h"
#include "BasicSorts.h"

namespace dataforge {

namespace detail {

template <typename T>
void mergeRanges(DynamicArray<T>& arr, T* buffer, size_t left, size_t mid, size_t right,
                 SortTelemetry& stats) {
    size_t i = left;
    size_t j = mid + 1;
    size_t k = left;

    while (i <= mid && j <= right) {
        ++stats.comparisons;
        if (!(arr[j] < arr[i])) {
            buffer[k++] = arr[i++];
        } else {
            buffer[k++] = arr[j++];
            ++stats.swaps;
        }
    }
    while (i <= mid) buffer[k++] = arr[i++];
    while (j <= right) buffer[k++] = arr[j++];

    for (size_t idx = left; idx <= right; ++idx) {
        arr[idx] = buffer[idx];
    }
}

template <typename T>
void mergeSortRecursive(DynamicArray<T>& arr, T* buffer, size_t left, size_t right,
                        SortTelemetry& stats) {
    if (left >= right) return;
    size_t mid = left + (right - left) / 2;
    mergeSortRecursive(arr, buffer, left, mid, stats);
    mergeSortRecursive(arr, buffer, mid + 1, right, stats);
    mergeRanges(arr, buffer, left, mid, right, stats);
}

// Median-of-three pivot selection avoids O(n^2) worst case on sorted data
template <typename T>
size_t medianOfThree(DynamicArray<T>& arr, size_t low, size_t high, SortTelemetry& stats) {
    size_t mid = low + (high - low) / 2;
    ++stats.comparisons;
    if (arr[mid] < arr[low]) {
        manualSwap(arr[low], arr[mid]);
        ++stats.swaps;
    }
    ++stats.comparisons;
    if (arr[high] < arr[low]) {
        manualSwap(arr[low], arr[high]);
        ++stats.swaps;
    }
    ++stats.comparisons;
    if (arr[high] < arr[mid]) {
        manualSwap(arr[mid], arr[high]);
        ++stats.swaps;
    }
    manualSwap(arr[mid], arr[high]);
    ++stats.swaps;
    return high;
}

template <typename T>
size_t partitionLomuto(DynamicArray<T>& arr, size_t low, size_t high, SortTelemetry& stats) {
    medianOfThree(arr, low, high, stats);
    T pivot = arr[high];
    size_t storeIdx = low;
    for (size_t j = low; j < high; ++j) {
        ++stats.comparisons;
        if (arr[j] < pivot) {
            if (storeIdx != j) {
                manualSwap(arr[storeIdx], arr[j]);
                ++stats.swaps;
            }
            ++storeIdx;
        }
    }
    manualSwap(arr[storeIdx], arr[high]);
    ++stats.swaps;
    return storeIdx;
}

template <typename T>
void quickSortRecursive(DynamicArray<T>& arr, size_t low, size_t high, SortTelemetry& stats) {
    if (low >= high) return;
    size_t pivotIdx = partitionLomuto(arr, low, high, stats);
    if (pivotIdx > low) {
        quickSortRecursive(arr, low, pivotIdx - 1, stats);
    }
    if (pivotIdx + 1 < high) {
        quickSortRecursive(arr, pivotIdx + 1, high, stats);
    }
}

} // namespace detail

// -----------------------------------------------------------------------------
// Merge Sort (Stable)
// Time Complexity: O(n log n) guaranteed | Space: O(n)
// -----------------------------------------------------------------------------
template <typename T>
SortTelemetry mergeSort(DynamicArray<T>& arr) {
    SortTelemetry stats;
    size_t n = arr.size();
    if (n < 2) return stats;

    T* buffer = new T[n];
    detail::mergeSortRecursive(arr, buffer, 0, n - 1, stats);
    delete[] buffer;
    return stats;
}

// -----------------------------------------------------------------------------
// Quick Sort (Median-of-Three Pivot)
// Time Complexity: Average O(n log n), Worst O(n^2) | Space: O(log n) stack
// -----------------------------------------------------------------------------
template <typename T>
SortTelemetry quickSort(DynamicArray<T>& arr) {
    SortTelemetry stats;
    size_t n = arr.size();
    if (n < 2) return stats;

    detail::quickSortRecursive(arr, 0, n - 1, stats);
    return stats;
}

// -----------------------------------------------------------------------------
// Mid-Element Median & Quartile / IQR Outlier Bounds (Lab 4)
// -----------------------------------------------------------------------------
struct QuartileBounds {
    double q1;
    double median;
    double q3;
    double iqr;
    double lowerFence;
    double upperFence;

    QuartileBounds()
        : q1(0.0), median(0.0), q3(0.0), iqr(0.0), lowerFence(0.0), upperFence(0.0) {}
};

inline double computeMedianFromSorted(const DynamicArray<double>& sorted, size_t start, size_t end) {
    size_t len = end - start;
    if (len == 0) return 0.0;
    size_t mid = start + len / 2;
    if (len % 2 == 1) {
        return sorted[mid];
    }
    return 0.5 * (sorted[mid - 1] + sorted[mid]);
}

inline QuartileBounds computeQuartileBounds(const DynamicArray<double>& values, double fenceMultiplier = 2.5) {
    QuartileBounds qb;
    if (values.empty()) return qb;

    DynamicArray<double> sorted = values;
    mergeSort(sorted);

    size_t n = sorted.size();
    qb.median = computeMedianFromSorted(sorted, 0, n);
    size_t mid = n / 2;
    if (n < 4) {
        qb.q1 = sorted[0];
        qb.q3 = sorted[n - 1];
    } else {
        qb.q1 = computeMedianFromSorted(sorted, 0, mid);
        qb.q3 = computeMedianFromSorted(sorted, (n % 2 == 0) ? mid : mid + 1, n);
    }
    qb.iqr = qb.q3 - qb.q1;
    double spread = (qb.iqr > 1e-9) ? qb.iqr : 1.0;
    qb.lowerFence = qb.q1 - fenceMultiplier * spread;
    qb.upperFence = qb.q3 + fenceMultiplier * spread;
    return qb;
}

} // namespace dataforge

#endif // DATAFORGE_ADVANCED_SORTS_H

