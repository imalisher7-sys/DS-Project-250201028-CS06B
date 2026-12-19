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

int runBenchmark(int argc, char* argv[]);