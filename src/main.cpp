#include <iostream>
#include <sstream>
#include <string>
#include <limits>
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

int retrieveBatch(const Order* orders, int count, int restaurantId, int pickupSlot,
                  Order* output) {
    int matches = 0;
    for (int i = 0; i < count; ++i) {
        const Order& order = orders[i];
        if (order.restaurantId == restaurantId && order.pickupSlot == pickupSlot) {
            if (output) {
                output[matches] = order;
            } else {
                std::cout << "Order " << order.orderId
                          << " (customer " << order.customerId << ")\n";
            }
            ++matches;
        }
    }

    if (!output && matches == 0) {
        std::cout << "No orders in this batch.\n";
    }
    return matches;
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

int dispatchBatch(Order* orders, int& count, int restaurantId, int pickupSlot,
                  Order* output) {
    int writeIndex = 0;
    int dispatched = 0;

    for (int readIndex = 0; readIndex < count; ++readIndex) {
        const Order& order = orders[readIndex];
        bool matchesBatch = order.restaurantId == restaurantId && order.pickupSlot == pickupSlot;

        if (matchesBatch) {
            if (output) {
                output[dispatched] = order;
            } else {
                std::cout << "Dispatched order " << order.orderId << '\n';
            }
            ++dispatched;
        } else {
            orders[writeIndex] = order;
            ++writeIndex;
        }
    }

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
    retrieveBstBatch(root, 5, 1200);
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
    if (argc >= 2 && std::string(argv[1]) == "--benchmark") {
        return runBenchmark(argc, argv);
    }

    if (argc == 2 && std::string(argv[1]) == "--bst-demo") {
        runBstDemo();
        return 0;
    }
    if (argc == 2 && std::string(argv[1]) == "--hash-demo") {
        return runHashDemo();
    }

    std::cout << "1. Array\n"
              << "2. BST\n"
              << "3. Hash Table (separate chaining)\n"
              << "0. Exit\n";

    int structureChoice;
    while (true) {
        if (!readNumber("Choose a data structure: ", structureChoice) || structureChoice == 0) {
            return 0;
        }
        if (structureChoice >= 1 && structureChoice <= 3) {
            break;
        }
        std::cout << "Choose 1 for Array, 2 for BST, 3 for Hash Table, or 0 to exit.\n";
    }

    const bool useBst = structureChoice == 2;
    const bool useHash = structureChoice == 3;
    const char* structureName = useHash ? "Hash Table" : (useBst ? "BST" : "Array");

    std::cout << "CSV path (Enter for built-in sample): ";
    std::string csvPath;
    if (!std::getline(std::cin, csvPath)) {
        return 0;
    }

    int capacity = 2;
    int count = 0;
    long long nextOrderId = 1;
    Order* orders = nullptr;
    BstNode* root = nullptr;
    HashTable table;

    {
        std::vector<Order> inputOrders;

        if (csvPath.empty()) {
            for (const Order& order : sampleOrders) {
                inputOrders.push_back(order);
            }
        } else if (!loadOrdersCsv(csvPath, inputOrders)) {
            return 1;
        }

        if (structureChoice == 1) {
            orders = new Order[capacity];
        }

        for (const Order& order : inputOrders) {
            if (useHash) {
                insertHash(table, order);
            } else if (useBst) {
                insertBst(root, order);
            } else {
                insertOrder(orders, count, capacity, order);
            }

            if (nextOrderId <= order.orderId) {
                nextOrderId = static_cast<long long>(order.orderId) + 1;
            }
        }

        std::cout << "Loaded " << inputOrders.size() << " orders.\n";
    }

    while (true) {
        std::cout << "\nOrderFlow - " << structureName << '\n'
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

            if (nextOrderId > std::numeric_limits<int>::max()) {
                std::cout << "Order ID limit reached.\n";
                continue;
            }

            Order order{static_cast<int>(nextOrderId),
                        restaurantId, pickupSlot, customerId};
            if (useHash) {
                insertHash(table, order);
            } else if (useBst) {
                insertBst(root, order);
            } else {
                insertOrder(orders, count, capacity, order);
            }
            std::cout << "Added order " << nextOrderId << '\n';
            ++nextOrderId;
        } else if (choice == 2) {
            int pending;
            if (useHash) pending = countHash(table, restaurantId, pickupSlot);
            else if (useBst) pending = countBst(root, restaurantId, pickupSlot);
            else pending = countBatch(orders, count, restaurantId, pickupSlot);
            std::cout << "Pending orders: " << pending << '\n';
        } else if (choice == 3) {
            std::cout << "Batch for restaurant " << restaurantId
                      << ", pickup slot " << pickupSlot << '\n';
            if (useHash) {
                retrieveHashBatch(table, restaurantId, pickupSlot);
            } else if (useBst) {
                retrieveBstBatch(root, restaurantId, pickupSlot);
            } else {
                retrieveBatch(orders, count, restaurantId, pickupSlot);
            }
        } else {
            int dispatched;
            if (useHash) dispatched = dispatchHash(table, restaurantId, pickupSlot);
            else if (useBst) dispatched = dispatchBst(root, restaurantId, pickupSlot);
            else dispatched = dispatchBatch(orders, count, restaurantId, pickupSlot);
            std::cout << "Dispatched count: " << dispatched << '\n';
        }
    }

    clearBst(root);
    delete[] orders;
    return 0;
}
