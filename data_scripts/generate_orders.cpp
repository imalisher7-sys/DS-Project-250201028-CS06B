#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>

int main() {
    const int totalOrders = 100000;
    const char* path = "data/generated/orders.csv";

    std::error_code error;
    std::filesystem::create_directories("data/generated", error);
    if (error) {
        std::cerr << "Could not create the data folder.\n";
        return 1;
    }

    std::ofstream file(path);
    if (!file) {
        std::cerr << "Could not create " << path << '\n';
        return 1;
    }

    std::mt19937 random(42);
    std::uniform_int_distribution<int> restaurant(1, 100);
    std::uniform_int_distribution<int> slot(0, 143);
    std::uniform_int_distribution<int> customer(1, 50000);

    file << "order_id,restaurant_id,pickup_slot,customer_id\n";

    for (int id = 1; id <= totalOrders; ++id) {
        int restaurantId = restaurant(random);
        int slotIndex = slot(random);
        int pickupSlot = (slotIndex / 6) * 100 + (slotIndex % 6) * 10;
        int customerId = customer(random);

        file << id << ',' << restaurantId << ','
             << pickupSlot << ',' << customerId << '\n';
    }

    file.close();
    if (!file) {
        std::cerr << "Writing the dataset failed.\n";
        return 1;
    }

    std::cout << "Generated " << totalOrders << " orders in " << path << '\n';
    return 0;
}