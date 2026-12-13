#include <iostream>
#include <sstream>
#include <string>
#include "orderflow.h"

void insertOrder(Order*& orders, int& count, int& capacity, Order order) {
    if (count == capacity) {
        int newCapacity = capacity * 2;
        Order* bigger = new Order[newCapacity];

        for (int i = 0; i < count; ++i) {
            bigger[i] = orders[i];
        }

        delete[] orders;
        orders = bigger;
        capacity = newCapacity;
    }

    orders[count] = order;
    ++count;
}

void printBatch(const Order* orders, int count, int restaurantId, int pickupSlot) {
    std::cout << "Batch for restaurant " << restaurantId
              << ", pickup slot " << pickupSlot << '\n';

    bool found = false;
    for (int i = 0; i < count; ++i) {
        const Order& order = orders[i];
        if (order.restaurantId == restaurantId && order.pickupSlot == pickupSlot) {
            std::cout << "Order " << order.orderId
                      << " (customer " << order.customerId << ")\n";
            found = true;
        }
    }

    if (!found) {
        std::cout << "No orders in this batch.\n";
    }
}

int countBatch(const Order* orders, int count, int restaurantId, int pickupSlot) {
    int matches = 0;

    for (int i = 0; i < count; ++i) {
        if (orders[i].restaurantId == restaurantId && orders[i].pickupSlot == pickupSlot) {
            ++matches;
        }
    }

    return matches;
} 

int dispatchBatch(Order* orders, int& count, int restaurantId, int pickupSlot) {
    int writeIndex = 0;

    for (int readIndex = 0; readIndex < count; ++readIndex) {
        const Order& order = orders[readIndex];
        bool matchesBatch = order.restaurantId == restaurantId && order.pickupSlot == pickupSlot;

        if (matchesBatch) {
            std::cout << "Dispatched order " << order.orderId << '\n';
        } else {
            orders[writeIndex] = order;
            ++writeIndex;
        }
    }

    int dispatched = count - writeIndex;
    count = writeIndex;
    return dispatched;
}

bool readNumber(const char* prompt, int& value) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            return false;
        }

        std::istringstream input(line);
        char extra;
        if ((input >> value) && !(input >> extra)) {
            return true;
        }

        std::cout << "Enter one whole number.\n";
    }
}

constexpr Order sampleOrders[] = {
    {101, 5, 1200, 501},
    {102, 8, 1200, 502},
    {103, 5, 1200, 503},
    {104, 5, 1210, 504}
};

void runBstDemo() {
    BstNode* root = nullptr;
    for (const Order& order : sampleOrders) {
        insertBst(root, order);
    }

    std::cout << "BST (5, 1200) count: " << countBst(root, 5, 1200) << '\n';
    printBstBatch(root, 5, 1200);
    std::cout << "BST (8, 1200) count: " << countBst(root, 8, 1200) << '\n';
    std::cout << "BST (5, 1210) count: " << countBst(root, 5, 1210) << '\n';
    std::cout << "BST (9, 1200) count: " << countBst(root, 9, 1200) << '\n';

    // Add keys that exercise the two-child case and preserve the successor's child.
insertBst(root, {105, 4, 1200, 505});
insertBst(root, {106, 6, 1200, 506});

std::cout << "\nDispatch the root batch (two children)\n";
int dispatched = dispatchBst(root, 5, 1200);
std::cout << "First dispatch count: " << dispatched << '\n';
dispatched = dispatchBst(root, 5, 1200);
std::cout << "Second dispatch count: " << dispatched << '\n';
std::cout << "Pending at (5, 1200): " << countBst(root, 5, 1200) << '\n';
std::cout << "Pending at (5, 1210): " << countBst(root, 5, 1210) << '\n';
std::cout << "Pending at (6, 1200): " << countBst(root, 6, 1200) << '\n';

std::cout << "\nDispatch a one-child node and a leaf\n";
int oneChild = dispatchBst(root, 8, 1200);
int leaf = dispatchBst(root, 4, 1200);
std::cout << "One-child dispatch count: " << oneChild << '\n';
std::cout << "Leaf dispatch count: " << leaf << '\n';
std::cout << "Pending at (6, 1200) afterward: " << countBst(root, 6, 1200) << '\n';

    clearBst(root);
}

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string(argv[1]) == "--bst-demo") {
        runBstDemo();
        return 0;
    }
    int capacity = 2;
    int count = 0;
    int nextOrderId = 105;
    Order* orders = new Order[capacity];

     for (const Order& order : sampleOrders) {
        insertOrder(orders, count, capacity, order);
    }

    std::cout << "Loaded 4 sample orders.\n";

    while (true) {
        std::cout << "\nOrderFlow - Array\n"
                  << "1. Insert an order\n"
                  << "2. Count a batch\n"
                  << "3. Show a batch\n"
                  << "4. Dispatch a batch\n"
                  << "0. Exit\n";

        int choice;
        if (!readNumber("Choose an option: ", choice) || choice == 0) {
            break;
        }
        if (choice < 1 || choice > 4) {
            std::cout << "Choose a number from 0 to 4.\n";
            continue;
        }

        int restaurantId;
        int pickupSlot;
        if (!readNumber("Restaurant ID: ", restaurantId) ||
            !readNumber("Pickup slot (e.g. 1200): ", pickupSlot)) {
            break;
        }

        bool validSlot = pickupSlot >= 0 && pickupSlot < 2400 &&
                         pickupSlot % 100 < 60 && pickupSlot % 10 == 0;
        if (restaurantId <= 0 || !validSlot) {
            std::cout << "Use a positive restaurant ID and a 10-minute slot like 1200.\n";
            continue;
        }

        if (choice == 1) {
            int customerId;
            if (!readNumber("Customer ID: ", customerId)) {
                break;
            }
            if (customerId <= 0) {
                std::cout << "Use a positive customer ID.\n";
                continue;
            }
            insertOrder(orders, count, capacity, {nextOrderId, restaurantId, pickupSlot, customerId});
            std::cout << "Added order " << nextOrderId << '\n';
            ++nextOrderId;
        } else if (choice == 2) {
            std::cout << "Pending orders: " << countBatch(orders, count, restaurantId, pickupSlot) << '\n';
        } else if (choice == 3) {
            printBatch(orders, count, restaurantId, pickupSlot);
        } else {
            int dispatched = dispatchBatch(orders, count, restaurantId, pickupSlot);
            std::cout << "Dispatched count: " << dispatched << '\n';
        }
    }

    delete[] orders;
    return 0;
}