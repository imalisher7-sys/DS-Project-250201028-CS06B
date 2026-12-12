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

int main() {
    int capacity = 2;
    int count = 0;
    Order* orders = new Order[capacity];

    insertOrder(orders, count, capacity, {101, 5, 1200, 501});
    insertOrder(orders, count, capacity, {102, 8, 1200, 502});
    insertOrder(orders, count, capacity, {103, 5, 1200, 503});
    insertOrder(orders, count, capacity, {104, 5, 1210, 504});

    printBatch(orders, count, 5, 1200);

    delete[] orders;
    return 0;
}