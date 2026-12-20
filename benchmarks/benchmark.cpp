#include "../src/orderflow.h"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <random>

#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#pragma comment(lib, "Psapi.lib")

namespace {
// A short name for the clock that measures elapsed time.
using Clock = std::chrono::steady_clock;
constexpr int rounds = 2500;
constexpr int operations = rounds * 4;

// Pick all requests before starting either timer. All structures get the
// same sequence, including some searches for a restaurant with no orders.
struct Request {
    int action; // Same numbers as the interactive menu.
    Order order;
};

bool prepareRequests(const std::vector<Order>& rows, Request* requests) {
    int lastId = 0;
    int lastRestaurant = 0;
    for (const Order& row : rows) {
        if (row.orderId > lastId) lastId = row.orderId;
        if (row.restaurantId > lastRestaurant) lastRestaurant = row.restaurantId;
    }
    if (lastId > std::numeric_limits<int>::max() - rounds ||
        lastRestaurant == std::numeric_limits<int>::max()) {
        std::cerr << "The dataset leaves no space for the benchmark IDs.\n";
        return false;
    }

    std::mt19937 random(73);
    std::uniform_int_distribution<int> pick(0, static_cast<int>(rows.size()) - 1);
    for (int i = 0; i < operations; ++i) {
        int action = i % 4 + 1; // Repeat 1, 2, 3, 4 like the four menu choices.
        Order order = rows[pick(random)];
        if (action == 1) {
            order.orderId = ++lastId;
        } else if ((action == 2 || action == 3) && (i / 4) % 5 == 0) {
            order.restaurantId = lastRestaurant + 1;
        }
        requests[i] = {action, order};
    }
    return true;
}

double milliseconds(Clock::time_point start, Clock::time_point end) {
    // The difference is a duration. Keep fractional milliseconds, e.g. 0.35.
    return std::chrono::duration<double, std::milli>(end - start).count();
}
} // namespace

// One process handles one structure and one size, giving each its own RAM peak.
int runBenchmark(int argc, char* argv[]) {
    const std::string name = argc == 4 ? argv[2] : "";
    const std::string size = argc == 4 ? argv[3] : "";
    if ((name != "Array" && name != "BST" && name != "Hash") ||
        (size != "10000" && size != "25000" && size != "50000" && size != "100000")) {
        std::cerr << "Usage: orderflow-bench.exe --benchmark Array|BST|Hash 10000|25000|50000|100000\n";
        return 1;
    }
    const bool useBst = name == "BST";
    const bool useHash = name == "Hash";
    const int n = std::stoi(size);
    std::vector<Order> rows;
    if (!loadOrdersCsv("data/generated/orders.csv", rows, n)) {
        return 1;
    }

    // These are shared test inputs and an output buffer. Only the selected
    // custom structure stores and manages pending orders during the test.
    // unique_ptr frees these temporary arrays automatically on return.
    std::unique_ptr<Request[]> requests(new Request[operations]);
    if (!prepareRequests(rows, requests.get())) return 1;
    // At most one new order is added per round. Even a single enormous
    // batch will fit in this buffer. output.get() gives its first address.
    std::unique_ptr<Order[]> output(new Order[n + rounds]);
    BstNode* root = nullptr;
    HashTable table;
    Order* orders = nullptr;
    int count = 0;
    int capacity = 2;

    // Timer 1 measures building the structure from the already parsed CSV.
    const auto buildStart = Clock::now();
    if (useHash) {
        // The first insertion also allocates and initializes the buckets.
        for (const Order& row : rows) insertHash(table, row);
    } else if (useBst) {
        for (const Order& row : rows) insertBst(root, row);
    } else {
        orders = new Order[capacity];
        for (const Order& row : rows) insertOrder(orders, count, capacity, row);
    }
    const auto buildEnd = Clock::now();

    // Timer 2 measures the 10,000 mixed operations and identical checks.
    // Each output buffer is reused. Nothing is printed inside this loop.
    long long counted = 0, retrieved = 0, dispatched = 0;
    unsigned long long check = 0;
    const auto mixedStart = Clock::now();
    for (int i = 0; i < operations; ++i) {
        const Request& request = requests[i];
        const Order& order = request.order;
        int restaurant = order.restaurantId;
        int slot = order.pickupSlot;
        int matches = 0;
        if (request.action == 1) {
            if (useHash) insertHash(table, order);
            else if (useBst) insertBst(root, order);
            else insertOrder(orders, count, capacity, order);
        } else if (request.action == 2) {
            if (useHash) matches = countHash(table, restaurant, slot);
            else if (useBst) matches = countBst(root, restaurant, slot);
            else matches = countBatch(orders, count, restaurant, slot);
            counted += matches;
        } else if (request.action == 3) {
            if (useHash) matches = retrieveHashBatch(table, restaurant, slot, output.get());
            else if (useBst) matches = retrieveBstBatch(root, restaurant, slot, output.get());
            else matches = retrieveBatch(orders, count, restaurant, slot, output.get());
            retrieved += matches;
        } else {
            if (useHash) matches = dispatchHash(table, restaurant, slot, output.get());
            else if (useBst) matches = dispatchBst(root, restaurant, slot, output.get());
            else matches = dispatchBatch(orders, count, restaurant, slot, output.get());
            dispatched += matches;
        }
        // Weight counts and IDs by request position so different answers
        // are easier to spot, even if the final number of orders is the same.
        check += (i + 1ULL) * matches;
        if (request.action == 3 || request.action == 4) {
            for (int j = 0; j < matches; ++j) {
                check += (i + 1ULL) * output[j].orderId;
            }
        }
    }
    const auto mixedEnd = Clock::now();

    // Windows reports the highest working set so far for this whole process.
    PROCESS_MEMORY_COUNTERS memory{};
    const bool measured = GetProcessMemoryInfo(GetCurrentProcess(), &memory, sizeof(memory)) != 0;
    clearBst(root);
    delete[] orders;
    if (!measured) {
        std::cerr << "Windows could not read peak RAM.\n";
        return 1;
    }
    const double peakMB = static_cast<double>(memory.PeakWorkingSetSize) / 1000000.0;
    std::cout << "structure,orders,operations,build_ms,mixed_ms,peak_ram_mb,"
                 "counted,retrieved,dispatched,answer_check\n";
    std::cout << std::fixed << std::setprecision(6)
              << name << ',' << n << ',' << operations << ','
              << milliseconds(buildStart, buildEnd) << ','
              << milliseconds(mixedStart, mixedEnd) << ',' << peakMB << ','
              << counted << ',' << retrieved << ',' << dispatched << ',' << check << '\n';
    return 0;
}
