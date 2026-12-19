#include "orderflow.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>

static bool parseOrderRow(const std::string& line, Order& order) {
    std::istringstream row(line);
    char comma1, comma2, comma3, extra;

    if (!(row >> order.orderId >> comma1 >> order.restaurantId >> comma2
              >> order.pickupSlot >> comma3 >> order.customerId)) {
        return false;
    }

    bool validSlot = order.pickupSlot >= 0 && order.pickupSlot < 2400 &&
                     order.pickupSlot % 100 < 60 && order.pickupSlot % 10 == 0;

    return comma1 == ',' && comma2 == ',' && comma3 == ',' &&
           !(row >> extra) && order.orderId > 0 && order.restaurantId > 0 &&
           order.customerId > 0 && validSlot;
}

bool loadOrdersCsv(const std::string& path, std::vector<Order>& records, std::size_t limit) {
    std::ifstream file(path);
    if (!file) {
        std::cerr << "Could not open " << path << '\n';
        return false;
    }

    std::string line;
    std::getline(file, line);
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    if (line != "order_id,restaurant_id,pickup_slot,customer_id") {
        std::cerr << "Invalid CSV header.\n";
        return false;
    }

    std::vector<Order> parsed;
    std::vector<int> ids;
    std::size_t lineNumber = 1;

    while ((limit == 0 || parsed.size() < limit) && std::getline(file, line)) {
        ++lineNumber;
        if (line.empty() || line == "\r") {
            continue;
        }

        Order order{};
        if (!parseOrderRow(line, order)) {
            std::cerr << "Invalid order at CSV line " << lineNumber << '\n';
            return false;
        }

        parsed.push_back(order);
        ids.push_back(order.orderId);
    }

    if (file.bad() || (file.fail() && !file.eof())) {
        std::cerr << "Error while reading " << path << '\n';
        return false;
    }

    if (limit > 0 && parsed.size() < limit) {
        std::cerr << "The CSV has fewer than " << limit << " orders.\n";
        return false;
    }

    std::sort(ids.begin(), ids.end());
    for (std::size_t i = 1; i < ids.size(); ++i) {
        if (ids[i] == ids[i - 1]) {
            std::cerr << "Duplicate order ID " << ids[i] << '\n';
            return false;
        }
    }

    records.swap(parsed);
    return true;
}