// HashTable.h
// Data structure 3: hash table with separate chaining, built from scratch.
// Keys are strings, values are of type V.
// Used by PuzzleStore for O(1) lookup of a puzzle by its ID and for
// finding duplicate puzzles (same 81-character grid) in O(1).
// The table doubles its size (rehash) when the load factor goes above 0.75.
#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <string>

template <typename V>
class HashTable {
private:
    struct HashEntry {
        std::string key;
        V value;
        HashEntry* next;  // next entry in the same bucket (chain)
        HashEntry(const std::string& k, const V& v, HashEntry* n) : key(k), value(v), next(n) {}
    };

    HashEntry** buckets;  // array of chains
    int capacity;         // number of buckets
    int count;            // number of stored keys

    // djb2 string hash.
    unsigned long hashKey(const std::string& key) const {
        unsigned long h = 5381;
        for (size_t i = 0; i < key.length(); i++) h = h * 33 + (unsigned char)key[i];
        return h % (unsigned long)capacity;
    }

    // Doubles the bucket array and moves every entry to its new bucket. O(n).
    void rehash() {
        int oldCapacity = capacity;
        HashEntry** oldBuckets = buckets;
        capacity = oldCapacity * 2 + 1;
        buckets = new HashEntry*[capacity];
        for (int i = 0; i < capacity; i++) buckets[i] = nullptr;
        for (int i = 0; i < oldCapacity; i++) {
            HashEntry* e = oldBuckets[i];
            while (e != nullptr) {
                HashEntry* nextEntry = e->next;
                unsigned long b = hashKey(e->key);
                e->next = buckets[b];  // move the node, no new allocation
                buckets[b] = e;
                e = nextEntry;
            }
        }
        delete[] oldBuckets;
    }

public:
    explicit HashTable(int initialCapacity = 101) {
        capacity = (initialCapacity > 0) ? initialCapacity : 101;
        count = 0;
        buckets = new HashEntry*[capacity];
        for (int i = 0; i < capacity; i++) buckets[i] = nullptr;
    }

    ~HashTable() {
        clear();
        delete[] buckets;
    }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Average O(1). Returns false if the key already exists (no duplicates).
    bool insert(const std::string& key, const V& value) {
        if (contains(key)) return false;
        if ((count + 1) * 4 > capacity * 3) rehash();  // load factor > 0.75
        unsigned long b = hashKey(key);
        buckets[b] = new HashEntry(key, value, buckets[b]);
        count++;
        return true;
    }

    // Average O(1). Copies the value into 'out' if the key is found.
    bool find(const std::string& key, V& out) const {
        HashEntry* e = buckets[hashKey(key)];
        while (e != nullptr) {
            if (e->key == key) { out = e->value; return true; }
            e = e->next;
        }
        return false;
    }

    bool contains(const std::string& key) const {
        V dummy;
        return find(key, dummy);
    }

    // Average O(1). Changes the value of an existing key.
    bool update(const std::string& key, const V& value) {
        HashEntry* e = buckets[hashKey(key)];
        while (e != nullptr) {
            if (e->key == key) { e->value = value; return true; }
            e = e->next;
        }
        return false;
    }

    // Average O(1). Unlinks and deletes the entry.
    bool remove(const std::string& key) {
        unsigned long b = hashKey(key);
        HashEntry* e = buckets[b];
        HashEntry* prev = nullptr;
        while (e != nullptr) {
            if (e->key == key) {
                if (prev == nullptr) buckets[b] = e->next;
                else prev->next = e->next;
                delete e;
                count--;
                return true;
            }
            prev = e;
            e = e->next;
        }
        return false;
    }

    // O(capacity + n): deletes every entry, keeps the bucket array.
    void clear() {
        for (int i = 0; i < capacity; i++) {
            HashEntry* e = buckets[i];
            while (e != nullptr) {
                HashEntry* nextEntry = e->next;
                delete e;
                e = nextEntry;
            }
            buckets[i] = nullptr;
        }
        count = 0;
    }

    int size() const { return count; }
    int getCapacity() const { return capacity; }
};

#endif
