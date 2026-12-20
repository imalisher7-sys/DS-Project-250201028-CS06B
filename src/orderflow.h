#pragma once

#include <cstddef>
#include <string>
#include <vector>

struct Order {
    int orderId;
    int restaurantId;
    int pickupSlot;
    int customerId;
};

bool loadOrdersCsv(const std::string& path,
                   std::vector<Order>& records,
                   std::size_t limit = 0);

// The CLI prints each matching order. The benchmark supplies a buffer
// large enough for every active order so it can collect matches silently.
void insertOrder(Order*& orders, int& count, int& capacity, Order order);
int countBatch(const Order* orders, int count, int restaurantId, int pickupSlot);
int retrieveBatch(const Order* orders, int count, int restaurantId, int pickupSlot,
                  Order* output = nullptr);
int dispatchBatch(Order* orders, int& count, int restaurantId, int pickupSlot,
                  Order* output = nullptr);

struct BstNode;

void insertBst(BstNode*& root, Order order);

int countBst(const BstNode* root, int restaurantId, int pickupSlot);

int retrieveBstBatch(const BstNode* root, int restaurantId, int pickupSlot,
                     Order* output = nullptr);

int dispatchBst(BstNode*& root, int restaurantId, int pickupSlot,
                Order* output = nullptr);

void clearBst(BstNode*& root);

struct HashBatch;

// Each bucket points to a chain of batches. Allocate buckets on first use.
struct HashTable {
    HashBatch** buckets = nullptr;

    HashTable() = default;
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;
    ~HashTable();
};

void insertHash(HashTable& table, Order order);
int countHash(const HashTable& table, int restaurantId, int pickupSlot);
int retrieveHashBatch(const HashTable& table, int restaurantId, int pickupSlot,
                      Order* output = nullptr);
int dispatchHash(HashTable& table, int restaurantId, int pickupSlot,
                 Order* output = nullptr);
void clearHash(HashTable& table);
int runHashDemo();

int runBenchmark(int argc, char* argv[]);
