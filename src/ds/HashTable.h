#ifndef DATAFORGE_HASH_TABLE_H
#define DATAFORGE_HASH_TABLE_H

// =============================================================================
// Lab 12 (Part A): Hash Tables (Separate Chaining vs. Linear Probing)
// Role in DataForge: Powers O(1) average GROUPBY category/sector aggregations
//                    and O(1) duplicate row detection, while tracking exact
//                    collision counts so X-Ray Mode can compare Chaining vs.
//                    Linear Probing head-to-head.
// Zero-STL Compliance: Custom FNV-1a string hash + manual buckets/chains.
// =============================================================================

#include <cstddef>
#include <cstdint>
#include <string>
#include "DynamicArray.h"

namespace dataforge {

// FNV-1a 64-bit string hash (fast, low collision rate)
inline size_t fnv1aHash(const std::string& key) {
    uint64_t hash = 14695981039346656037ULL;
    for (size_t i = 0; i < key.size(); ++i) {
        hash ^= static_cast<unsigned char>(key[i]);
        hash *= 1099511628211ULL;
    }
    return static_cast<size_t>(hash);
}

// -----------------------------------------------------------------------------
// 1. Separate Chaining Hash Table (O(1) average lookup/insert)
// -----------------------------------------------------------------------------
template <typename ValT>
class ChainingHashTable {
private:
    struct Node {
        std::string key;
        ValT value;
        Node* next;
        Node(const std::string& k, const ValT& v, Node* nxt)
            : key(k), value(v), next(nxt) {}
    };

    Node** buckets_;
    size_t bucketCount_;
    size_t itemCount_;
    size_t collisions_;

    void rehash(size_t newBucketCount) {
        Node** newBuckets = new Node*[newBucketCount];
        for (size_t i = 0; i < newBucketCount; ++i) newBuckets[i] = nullptr;

        for (size_t i = 0; i < bucketCount_; ++i) {
            Node* curr = buckets_[i];
            while (curr != nullptr) {
                Node* nxt = curr->next;
                size_t idx = fnv1aHash(curr->key) % newBucketCount;
                curr->next = newBuckets[idx];
                newBuckets[idx] = curr;
                curr = nxt;
            }
        }
        delete[] buckets_;
        buckets_ = newBuckets;
        bucketCount_ = newBucketCount;
    }

public:
    explicit ChainingHashTable(size_t initialBuckets = 31)
        : buckets_(nullptr), bucketCount_(initialBuckets > 0 ? initialBuckets : 31),
          itemCount_(0), collisions_(0) {
        buckets_ = new Node*[bucketCount_];
        for (size_t i = 0; i < bucketCount_; ++i) buckets_[i] = nullptr;
    }

    ~ChainingHashTable() {
        clear();
        delete[] buckets_;
    }

    ChainingHashTable(const ChainingHashTable&) = delete;
    ChainingHashTable& operator=(const ChainingHashTable&) = delete;

    // Insert or update key - Average O(1)
    void put(const std::string& key, const ValT& value) {
        if ((itemCount_ + 1) * 4 > bucketCount_ * 3) { // Load factor > 0.75
            rehash(bucketCount_ * 2 + 1);
        }
        size_t idx = fnv1aHash(key) % bucketCount_;
        Node* curr = buckets_[idx];
        while (curr != nullptr) {
            if (curr->key == key) {
                curr->value = value;
                return;
            }
            curr = curr->next;
        }
        if (buckets_[idx] != nullptr) {
            ++collisions_;
        }
        buckets_[idx] = new Node(key, value, buckets_[idx]);
        ++itemCount_;
    }

    // Retrieve pointer to value if present - Average O(1)
    ValT* get(const std::string& key) {
        size_t idx = fnv1aHash(key) % bucketCount_;
        Node* curr = buckets_[idx];
        while (curr != nullptr) {
            if (curr->key == key) return &(curr->value);
            curr = curr->next;
        }
        return nullptr;
    }

    const ValT* get(const std::string& key) const {
        size_t idx = fnv1aHash(key) % bucketCount_;
        Node* curr = buckets_[idx];
        while (curr != nullptr) {
            if (curr->key == key) return &(curr->value);
            curr = curr->next;
        }
        return nullptr;
    }

    bool contains(const std::string& key) const {
        return get(key) != nullptr;
    }

    // Visit all stored key-value pairs - O(n + m)
    template <typename Visitor>
    void forEach(Visitor visit) const {
        for (size_t i = 0; i < bucketCount_; ++i) {
            Node* curr = buckets_[i];
            while (curr != nullptr) {
                visit(curr->key, curr->value);
                curr = curr->next;
            }
        }
    }

    size_t size() const { return itemCount_; }
    size_t bucketCount() const { return bucketCount_; }
    size_t collisionCount() const { return collisions_; }
    double loadFactor() const {
        return static_cast<double>(itemCount_) / static_cast<double>(bucketCount_);
    }

    void clear() {
        for (size_t i = 0; i < bucketCount_; ++i) {
            Node* curr = buckets_[i];
            while (curr != nullptr) {
                Node* nxt = curr->next;
                delete curr;
                curr = nxt;
            }
            buckets_[i] = nullptr;
        }
        itemCount_ = 0;
        collisions_ = 0;
    }
};

// -----------------------------------------------------------------------------
// 2. Linear Probing (Open Addressing) Hash Table (O(1) average lookup/insert)
// -----------------------------------------------------------------------------
template <typename ValT>
class LinearProbingHashTable {
private:
    enum class SlotState { EMPTY, OCCUPIED, DELETED };

    struct Slot {
        std::string key;
        ValT value;
        SlotState state;
        Slot() : key(""), value(ValT()), state(SlotState::EMPTY) {}
    };

    Slot* table_;
    size_t capacity_;
    size_t itemCount_;
    size_t collisions_;

    void rehash(size_t newCapacity) {
        Slot* oldTable = table_;
        size_t oldCap = capacity_;

        table_ = new Slot[newCapacity];
        capacity_ = newCapacity;
        itemCount_ = 0;

        for (size_t i = 0; i < oldCap; ++i) {
            if (oldTable[i].state == SlotState::OCCUPIED) {
                putInternal(oldTable[i].key, oldTable[i].value, false);
            }
        }
        delete[] oldTable;
    }

    void putInternal(const std::string& key, const ValT& value, bool trackCollisions) {
        size_t idx = fnv1aHash(key) % capacity_;
        size_t firstDeleted = capacity_;

        for (size_t step = 0; step < capacity_; ++step) {
            size_t probe = (idx + step) % capacity_;
            if (table_[probe].state == SlotState::OCCUPIED) {
                if (table_[probe].key == key) {
                    table_[probe].value = value;
                    return;
                }
                if (trackCollisions) ++collisions_;
            } else if (table_[probe].state == SlotState::DELETED) {
                if (firstDeleted == capacity_) firstDeleted = probe;
            } else {
                size_t target = (firstDeleted != capacity_) ? firstDeleted : probe;
                table_[target].key = key;
                table_[target].value = value;
                table_[target].state = SlotState::OCCUPIED;
                ++itemCount_;
                return;
            }
        }
    }

public:
    explicit LinearProbingHashTable(size_t initialCapacity = 31)
        : table_(nullptr), capacity_(initialCapacity > 0 ? initialCapacity : 31),
          itemCount_(0), collisions_(0) {
        table_ = new Slot[capacity_];
    }

    ~LinearProbingHashTable() {
        delete[] table_;
    }

    LinearProbingHashTable(const LinearProbingHashTable&) = delete;
    LinearProbingHashTable& operator=(const LinearProbingHashTable&) = delete;

    void put(const std::string& key, const ValT& value) {
        if ((itemCount_ + 1) * 10 > capacity_ * 6) { // Keep load factor <= 0.6
            rehash(capacity_ * 2 + 1);
        }
        putInternal(key, value, true);
    }

    ValT* get(const std::string& key) {
        size_t idx = fnv1aHash(key) % capacity_;
        for (size_t step = 0; step < capacity_; ++step) {
            size_t probe = (idx + step) % capacity_;
            if (table_[probe].state == SlotState::EMPTY) return nullptr;
            if (table_[probe].state == SlotState::OCCUPIED && table_[probe].key == key) {
                return &(table_[probe].value);
            }
        }
        return nullptr;
    }

    bool contains(const std::string& key) {
        return get(key) != nullptr;
    }

    size_t size() const { return itemCount_; }
    size_t capacity() const { return capacity_; }
    size_t collisionCount() const { return collisions_; }
    double loadFactor() const {
        return static_cast<double>(itemCount_) / static_cast<double>(capacity_);
    }

    void clear() {
        for (size_t i = 0; i < capacity_; ++i) {
            table_[i].state = SlotState::EMPTY;
        }
        itemCount_ = 0;
        collisions_ = 0;
    }
};

} // namespace dataforge

#endif // DATAFORGE_HASH_TABLE_H

