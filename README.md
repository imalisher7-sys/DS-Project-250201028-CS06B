# OrderFlow: Food Delivery Order Batching & Retrieval Engine

**Muhammad Ali Sher** · 250201028 · CS06B · Individual Data Structures project

OrderFlow groups pending orders by **restaurant ID and ten-minute pickup slot**. Dispatching restaurant 5's noon batch removes every order in that batch and leaves the 12:10 orders in place. The same C++17 console menu runs on three custom implementations.

[Technical report](report/OrderFlow.pdf) · [Excel comparison and graphs](benchmarks/OrderFlow-comparison.xlsx) · [36 benchmark trials](benchmarks/array_bst_hash.csv)

## Results at 100,000 initial orders

Each value is the median of three trials. The mixed workload contains 10,000 requests.

| Structure | Build (ms) | Mixed workload (ms) | Peak RAM (MB) |
|---|---:|---:|---:|
| Unsorted dynamic array | 3.078 | 1,170.075 | 13.783 |
| Binary search tree (BST) | 77.475 | 10.192 | 14.844 |
| Hash table with separate chaining | 26.761 | 5.088 | 14.701 |

The array built fastest and used the least peak RAM. The hash table completed the mixed workload fastest at every tested size. It locates the relevant bucket before checking batch keys, while the array scans every pending order for each count, retrieval or dispatch.

## Build and try the sample

Open **x64 Developer PowerShell** for Visual Studio 2022 with the C++ tools and Windows SDK installed. Run these commands from the repository root.

```powershell
cl /nologo /std:c++17 /EHsc /O2 /W4 /Fe:orderflow-bench.exe src\main.cpp src\bst.cpp src\hash.cpp src\csv_loader.cpp benchmarks\benchmark.cpp
.\orderflow-bench.exe
```

1. Choose `1` for Array, `2` for BST or `3` for Hash Table.
2. Enter `data/sample_orders.csv` or press Enter for the built-in sample.
3. Use restaurant `5` and pickup slot `1200` for each action. **Count** (`2`) returns 2. **Show** (`3`) lists orders 101 and 103. **Dispatch** (`4`) removes both. A second dispatch returns 0.
4. Count restaurant `5` at `1210`. One order remains in that batch. Choose `1` to insert an order or `0` to exit.

Run `.\orderflow-bench.exe --bst-demo` to exercise tree deletion or `.\orderflow-bench.exe --hash-demo` to check that dispatch preserves a different batch in the same bucket.

## Reproduce the comparison

```powershell
cl /nologo /std:c++17 /EHsc /W4 /Fe:generate-orders.exe data_scripts\generate_orders.cpp
.\generate-orders.exe
.\benchmarks\run.ps1
```

The generator uses seed 42 to write 100,000 synthetic records to `data/generated/orders.csv`. The columns are `order_id,restaurant_id,pickup_slot,customer_id`. Slots use integer HHMM values at ten-minute intervals.

The runner tests the first 10,000, 25,000, 50,000 and 100,000 records. Each structure receives the same requests at each size (seed 73), with 2,500 each of insert, count, retrieve and dispatch. Three trials rotate the run order. To run a single case, use `.\orderflow-bench.exe --benchmark Hash 10000`.

The runner compares operation totals and a weighted check of counts and order IDs before replacing `benchmarks/array_bst_hash.csv`. All 36 recorded trials agreed within each size. The sample and collision tests check individual orders too.

The workbook and report use the 21 December 2026 run of commit `7eabe06`. Repeating the experiment changes the timing values. The Excel workbook contains its own copy of the trial data. The earlier two-structure trial in `benchmarks/array_vs_bst.csv` is kept separately.

`std::chrono::steady_clock` times the initial build and the mixed workload separately. The mixed timer includes result checks. Both timers exclude CSV parsing, request generation and printing. Peak RAM is the Windows process peak working set, including input and temporary buffers, in decimal MB.

## Complexity

Let `n` be pending orders, `k` matching orders, `h` tree height, `c` the selected bucket's chain length and `m` the bucket count (10,007).

| Structure | Insert | Count | Retrieve or dispatch | Storage |
|---|---|---|---|---|
| [Array](src/main.cpp) | O(1) amortized, O(n) on resize | O(n) | O(n) | O(capacity) |
| [BST](src/bst.cpp) | O(h) | O(h) | O(h + k) | O(n) |
| [Hash](src/hash.cpp) | O(1 + c) | O(1 + c) | O(1 + c + k) | O(m + n) |

The first hash insertion also initializes the buckets in O(m). Both indexed structures cache batch counts and append orders to linked lists. A skewed tree or a long collision chain can make lookup linear in the number of distinct batches.

## AI assistance

I used ChatGPT and Codex to help design and write code, debug errors, set up and test the benchmarks, analyse the recorded measurements and draft the report and documentation.
