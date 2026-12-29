#ifndef DATAFORGE_DYNAMIC_ARRAY_H
#define DATAFORGE_DYNAMIC_ARRAY_H

// =============================================================================
// Lab 2: Dynamic Arrays (Manual Memory Management with new[] / delete[])
// Role in DataForge: Stores CSV rows, columns, and numeric series with manual
//                    resizing, traversal, sum, min, max, and average analytics.
// Zero-STL Compliance: Pure C++ template; no <vector> or <algorithm>.
// =============================================================================

#include <cstddef>
#include <stdexcept>
#include <cmath>

namespace dataforge {

template <typename T>
class DynamicArray {
private:
    T* data_;
    size_t size_;
    size_t capacity_;

    void grow(size_t minCapacity) {
        size_t newCap = (capacity_ == 0) ? 8 : capacity_ * 2;
        if (newCap < minCapacity) {
            newCap = minCapacity;
        }
        T* newData = new T[newCap];
        for (size_t i = 0; i < size_; ++i) {
            newData[i] = data_[i];
        }
        delete[] data_;
        data_ = newData;
        capacity_ = newCap;
    }

public:
    // Default constructor - O(1)
    DynamicArray() : data_(nullptr), size_(0), capacity_(0) {}

    // Pre-sized constructor - O(n)
    explicit DynamicArray(size_t initialCapacity)
        : data_(nullptr), size_(0), capacity_(0) {
        if (initialCapacity > 0) {
            data_ = new T[initialCapacity];
            capacity_ = initialCapacity;
        }
    }

    // Copy constructor (Deep Copy) - O(n)
    DynamicArray(const DynamicArray& other)
        : data_(nullptr), size_(other.size_), capacity_(other.capacity_) {
        if (capacity_ > 0) {
            data_ = new T[capacity_];
            for (size_t i = 0; i < size_; ++i) {
                data_[i] = other.data_[i];
            }
        }
    }

    // Copy assignment operator (Strong exception safety via copy-and-swap style) - O(n)
    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            T* newData = nullptr;
            if (other.capacity_ > 0) {
                newData = new T[other.capacity_];
                for (size_t i = 0; i < other.size_; ++i) {
                    newData[i] = other.data_[i];
                }
            }
            delete[] data_;
            data_ = newData;
            size_ = other.size_;
            capacity_ = other.capacity_;
        }
        return *this;
    }

    // Destructor - O(1)
    ~DynamicArray() {
        delete[] data_;
        data_ = nullptr;
        size_ = 0;
        capacity_ = 0;
    }

    // Reserve capacity without changing size - O(n)
    void reserve(size_t newCap) {
        if (newCap > capacity_) {
            grow(newCap);
        }
    }

    // Resize array with default/fill value - O(n)
    void resize(size_t newSize, const T& fillValue = T()) {
        if (newSize > capacity_) {
            grow(newSize);
        }
        for (size_t i = size_; i < newSize; ++i) {
            data_[i] = fillValue;
        }
        size_ = newSize;
    }

    // Append element at back - Amortized O(1)
    void pushBack(const T& value) {
        if (size_ >= capacity_) {
            grow(size_ + 1);
        }
        data_[size_++] = value;
    }

    // Remove last element - O(1)
    void popBack() {
        if (size_ > 0) {
            --size_;
        }
    }

    // Remove element at index preserving order - O(n)
    void removeAt(size_t index) {
        if (index >= size_) {
            throw std::out_of_range("DynamicArray::removeAt index out of range");
        }
        for (size_t i = index; i + 1 < size_; ++i) {
            data_[i] = data_[i + 1];
        }
        --size_;
    }

    // Clear elements while retaining allocated buffer - O(1)
    void clear() {
        size_ = 0;
    }

    // Bounds-checked access - O(1)
    T& at(size_t index) {
        if (index >= size_) {
            throw std::out_of_range("DynamicArray::at index out of range");
        }
        return data_[index];
    }

    const T& at(size_t index) const {
        if (index >= size_) {
            throw std::out_of_range("DynamicArray::at index out of range");
        }
        return data_[index];
    }

    // Direct indexing - O(1)
    T& operator[](size_t index) { return data_[index]; }
    const T& operator[](size_t index) const { return data_[index]; }

    // Raw pointer access (for low-level algorithms) - O(1)
    T* raw() { return data_; }
    const T* raw() const { return data_; }

    size_t size() const { return size_; }
    size_t capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

    // Linear search - O(n)
    int indexOf(const T& target) const {
        for (size_t i = 0; i < size_; ++i) {
            if (data_[i] == target) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    bool contains(const T& target) const {
        return indexOf(target) != -1;
    }
};

// Numeric statistics helpers for DynamicArray<double> (Lab 2 analytics)
struct NumericStats {
    size_t count;
    double sum;
    double minVal;
    double maxVal;
    double mean;
    double stdDev;

    NumericStats()
        : count(0), sum(0.0), minVal(0.0), maxVal(0.0), mean(0.0), stdDev(0.0) {}
};

inline NumericStats computeNumericStats(const DynamicArray<double>& arr) {
    NumericStats stats;
    if (arr.empty()) {
        return stats;
    }
    stats.count = arr.size();
    stats.minVal = arr[0];
    stats.maxVal = arr[0];
    stats.sum = 0.0;

    for (size_t i = 0; i < arr.size(); ++i) {
        double v = arr[i];
        stats.sum += v;
        if (v < stats.minVal) stats.minVal = v;
        if (v > stats.maxVal) stats.maxVal = v;
    }
    stats.mean = stats.sum / static_cast<double>(stats.count);

    double sqDiffSum = 0.0;
    for (size_t i = 0; i < arr.size(); ++i) {
        double d = arr[i] - stats.mean;
        sqDiffSum += d * d;
    }
    stats.stdDev = std::sqrt(sqDiffSum / static_cast<double>(stats.count));
    return stats;
}

} // namespace dataforge

#endif // DATAFORGE_DYNAMIC_ARRAY_H

