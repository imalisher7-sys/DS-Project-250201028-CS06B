#pragma once

struct Order {
    int orderId;
    int restaurantId;
    int pickupSlot;
    int customerId;
};

struct BstNode;

void insertBst(BstNode*& root, Order order);
int countBst(const BstNode* root, int restaurantId, int pickupSlot);
void printBstBatch(const BstNode* root, int restaurantId, int pickupSlot);
int dispatchBst(BstNode*& root, int restaurantId, int pickupSlot);
void clearBst(BstNode*& root);