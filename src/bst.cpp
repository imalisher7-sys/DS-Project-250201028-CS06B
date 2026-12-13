#include "orderflow.h"
#include <iostream>

struct BstOrderNode {
    Order order;
    BstOrderNode* next = nullptr;
};

struct BstNode {
    int restaurantId;
    int pickupSlot;
    BstNode* left = nullptr;
    BstNode* right = nullptr;
    BstOrderNode* first = nullptr;
    BstOrderNode* last = nullptr;
    int orderCount = 0;
};

static int compareBatch(int restaurantId, int pickupSlot, const BstNode& node) {
    if (restaurantId != node.restaurantId) {
        return restaurantId < node.restaurantId ? -1 : 1;
    }
    if (pickupSlot != node.pickupSlot) {
        return pickupSlot < node.pickupSlot ? -1 : 1;
    }
    return 0;
}

void insertBst(BstNode*& root, Order order) {
    if (root == nullptr) {
        root = new BstNode{order.restaurantId, order.pickupSlot};
    }

    int comparison = compareBatch(order.restaurantId, order.pickupSlot, *root);
    if (comparison < 0) {
        insertBst(root->left, order);
        return;
    }
    if (comparison > 0) {
        insertBst(root->right, order);
        return;
    }

    BstOrderNode* entry = new BstOrderNode{order};
    if (root->last == nullptr) {
        root->first = entry;
    } else {
        root->last->next = entry;
    }
    root->last = entry;
    ++root->orderCount;
}

static const BstNode* findBstBatch(const BstNode* root, int restaurantId, int pickupSlot) {
    while (root != nullptr) {
        int comparison = compareBatch(restaurantId, pickupSlot, *root);
        if (comparison == 0) {
            return root;
        }
        root = comparison < 0 ? root->left : root->right;
    }
    return nullptr;
}

int countBst(const BstNode* root, int restaurantId, int pickupSlot) {
    const BstNode* batch = findBstBatch(root, restaurantId, pickupSlot);
    return batch == nullptr ? 0 : batch->orderCount;
}

void printBstBatch(const BstNode* root, int restaurantId, int pickupSlot) {
    const BstNode* batch = findBstBatch(root, restaurantId, pickupSlot);
    if (batch == nullptr) {
        std::cout << "No orders in this batch.\n";
        return;
    }

    for (const BstOrderNode* entry = batch->first; entry != nullptr; entry = entry->next) {
        std::cout << "Order " << entry->order.orderId
                  << " (customer " << entry->order.customerId << ")\n";
    }
}

void clearBst(BstNode*& root) {
    if (root == nullptr) {
        return;
    }

    clearBst(root->left);
    clearBst(root->right);
    while (root->first != nullptr) {
        BstOrderNode* entry = root->first;
        root->first = entry->next;
        delete entry;
    }
    delete root;
    root = nullptr;
}