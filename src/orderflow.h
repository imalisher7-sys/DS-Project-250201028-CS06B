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

struct BstNode;

void insertBst(BstNode*& root, Order order);

int countBst(const BstNode* root, int restaurantId, int pickupSlot);

void printBstBatch(const BstNode* root, int restaurantId, int pickupSlot);

int dispatchBst(BstNode*& root, int restaurantId, int pickupSlot);

void clearBst(BstNode*& root);