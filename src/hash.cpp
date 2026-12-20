#include "orderflow.h"
#include <iostream>

// The generator uses 100 restaurants and 144 ten-minute slots per day.
// Separate chaining lets multiple distinct batches share a bucket.
constexpr int bucketCount = 10007;

struct HashOrderNode {
    Order order;
    HashOrderNode* next = nullptr;
};

struct HashBatch {
    int restaurantId;
    int pickupSlot;
    HashOrderNode* first = nullptr;
    HashOrderNode* last = nullptr;
    int orderCount = 0;
    HashBatch* next = nullptr;  // Next distinct batch in this bucket.
};

static int bucketIndex(int restaurantId, int pickupSlot) {
    // Convert HHMM to slot 0..143. Use wide arithmetic for large IDs.
    int slot = (pickupSlot / 100) * 6 + (pickupSlot % 100) / 10;
    long long key = 144LL * restaurantId + slot;
    return static_cast<int>(key % bucketCount);
}

static HashBatch* findBatch(const HashTable& table, int restaurantId, int pickupSlot) {
    if (!table.buckets) return nullptr;

    int index = bucketIndex(restaurantId, pickupSlot);
    HashBatch* batch = table.buckets[index];
    while (batch) {
        if (batch->restaurantId == restaurantId && batch->pickupSlot == pickupSlot) {
            return batch;
        }
        batch = batch->next;
    }
    return nullptr;
}

void insertHash(HashTable& table, Order order) {
    if (!table.buckets) {
        table.buckets = new HashBatch*[bucketCount]{};
    }
    HashBatch* batch = findBatch(table, order.restaurantId, order.pickupSlot);
    if (!batch) {
        int index = bucketIndex(order.restaurantId, order.pickupSlot);
        batch = new HashBatch{order.restaurantId, order.pickupSlot};
        batch->next = table.buckets[index];
        table.buckets[index] = batch;
    }

    // Append to the tail so orders come back in insertion order.
    HashOrderNode* entry = new HashOrderNode{order};
    if (batch->last) {
        batch->last->next = entry;
    } else {
        batch->first = entry;
    }
    batch->last = entry;
    ++batch->orderCount;
}

int countHash(const HashTable& table, int restaurantId, int pickupSlot) {
    const HashBatch* batch = findBatch(table, restaurantId, pickupSlot);
    return batch ? batch->orderCount : 0;
}

int retrieveHashBatch(const HashTable& table, int restaurantId, int pickupSlot,
                      Order* output) {
    const HashBatch* batch = findBatch(table, restaurantId, pickupSlot);
    if (!batch) {
        if (!output) std::cout << "No orders in this batch.\n";
        return 0;
    }
    int matches = 0;
    for (const HashOrderNode* node = batch->first; node; node = node->next) {
        if (output) {
            output[matches] = node->order;
        } else {
            std::cout << "Order " << node->order.orderId
                      << " (customer " << node->order.customerId << ")\n";
        }
        ++matches;
    }
    return matches;
}

// Delete just one batch. Only a live dispatch needs to return or print orders.
static int deleteBatch(HashBatch* batch, Order* output, bool printOrders) {
    int removed = 0;
    HashOrderNode* node = batch->first;
    while (node) {
        if (output) {
            output[removed] = node->order;
        } else if (printOrders) {
            std::cout << "Dispatched order " << node->order.orderId << '\n';
        }
        HashOrderNode* next = node->next;
        delete node;
        node = next;
        ++removed;
    }
    delete batch;
    return removed;
}

int dispatchHash(HashTable& table, int restaurantId, int pickupSlot, Order* output) {
    if (!table.buckets) return 0;
    int index = bucketIndex(restaurantId, pickupSlot);
    HashBatch* previous = nullptr;
    HashBatch* batch = table.buckets[index];
    while (batch) {
        if (batch->restaurantId == restaurantId && batch->pickupSlot == pickupSlot) {
            // Unlink only this key. Other batches in the chain must survive.
            if (previous) previous->next = batch->next;
            else table.buckets[index] = batch->next;
            return deleteBatch(batch, output, output == nullptr);
        }
        previous = batch;
        batch = batch->next;
    }
    return 0;
}

void clearHash(HashTable& table) {
    if (!table.buckets) return;
    for (int i = 0; i < bucketCount; ++i) {
        HashBatch* batch = table.buckets[i];
        while (batch) {
            HashBatch* next = batch->next;
            deleteBatch(batch, nullptr, false);
            batch = next;
        }
    }
    delete[] table.buckets;
    table.buckets = nullptr;
}

HashTable::~HashTable() {
    clearHash(*this);
}

int runHashDemo() {
    HashTable table;
    Order output[3]{};
    // 5*144 + 72 = 792. 74*144 + 143 = 10799, also 792 modulo 10007.
    insertHash(table, {101, 5, 1200, 501});
    insertHash(table, {102, 74, 2350, 502});
    insertHash(table, {103, 5, 1200, 503});

    std::cout << "Testing two batches in bucket " << bucketIndex(5, 1200) << '\n';
    if (bucketIndex(5, 1200) != bucketIndex(74, 2350) ||
        countHash(table, 5, 1200) != 2 ||
        retrieveHashBatch(table, 5, 1200, output) != 2 ||
        output[0].orderId != 101 || output[1].orderId != 103 ||
        dispatchHash(table, 5, 1200) != 2 ||
        dispatchHash(table, 5, 1200) != 0 ||
        countHash(table, 5, 1200) != 0 ||
        retrieveHashBatch(table, 74, 2350, output) != 1 ||
        output[0].orderId != 102) {
        std::cerr << "FAIL - hash table test\n";
        return 1;
    }
    std::cout << "PASS - order 102 survived the collision and repeat dispatch.\n";
    return 0;
}
