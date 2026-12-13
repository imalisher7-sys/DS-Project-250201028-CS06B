#include <iostream>

struct Order {
    int orderId;
    int restaurantId;
    int pickupSlot;
    int customerId;
};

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

int main() {
    int capacity = 2;
    int count = 0;
    Order* orders = new Order[capacity];

    insertOrder(orders, count, capacity, {101, 5, 1200, 501});
    insertOrder(orders, count, capacity, {102, 8, 1200, 502});
    insertOrder(orders, count, capacity, {103, 5, 1200, 503});
    insertOrder(orders, count, capacity, {104, 5, 1210, 504});

std::cout << "Before dispatch\n";
printBatch(orders, count, 5, 1200);

int beforeCount = countBatch(orders, count, 5, 1200);
std::cout << "Pending count before dispatch: " << beforeCount << '\n';

std::cout << "\nDispatching the batch\n";
int dispatched = dispatchBatch(orders, count, 5, 1200);
std::cout << "Dispatched count: " << dispatched << '\n';

std::cout << "\nAfter dispatch\n";
printBatch(orders, count, 5, 1200);

int afterCount = countBatch(orders, count, 5, 1200);
std::cout << "Pending count after dispatch: " << afterCount << '\n';

std::cout << "\nChecking the other batches\n";
printBatch(orders, count, 8, 1200);
printBatch(orders, count, 5, 1210);

std::cout << "\nTrying the same dispatch again\n";
dispatched = dispatchBatch(orders, count, 5, 1200);
std::cout << "Dispatched count: " << dispatched << '\n';

    delete[] orders;
    return 0;
}