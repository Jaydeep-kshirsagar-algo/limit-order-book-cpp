
# C++17 Limit Order Book (Price-Time Priority Matching Engine)

A low-latency, single-threaded **Limit Order Book (LOB)** and matching engine built in modern **C++17**, implementing strict **Price-Time Priority (FIFO)** order execution, partial fills, and `O(1)` order lookup for cancellations.

## Architecture & Data Structures

| Component | Data Structure | Time Complexity | Purpose |
| :--- | :--- | :--- | :--- |
| **Bid Book** | `std::map<double, std::deque<Order>, std::greater<double>>` | `O(log M)` insert, `O(1)` best bid | Keeps buy orders sorted highest-price first |
| **Ask Book** | `std::map<double, std::deque<Order>>` | `O(log M)` insert, `O(1)` best ask | Keeps sell orders sorted lowest-price first |
| **Price Level Queue** | `std::deque<Order>` | `O(1)` push/pop | Enforces FIFO time priority at identical price levels |
| **Order Index** | `std::unordered_map<uint64_t, std::pair<Side, double>>` | `O(1)` average | Direct order lookup by ID for fast cancellations |

*(Where *M* is the number of active distinct price levels.)*

## Features
- **Price-Time Priority Matching:** Automatically crosses the spread whenever `Best Bid >= Best Ask`, filling oldest resting orders first.
- **Partial & Multi-Level Fills:** Large aggressive orders sweep across multiple price levels and leave remaining unfilled quantity resting on the book.
- **Order Cancellation:** Instant lookup via hash map to locate and remove resting orders by ID.
- **High-Resolution Benchmarking:** Built-in `std::chrono::high_resolution_clock` benchmark measuring throughput (orders/sec) and average per-order latency (ns/order).

## Benchmark Results (100,000 Orders, `-O3`)
- **Total Orders Processed:** 100,000
- **Throughput:** ~3,836,121 orders/sec
- **Average Latency:** ~260.7 ns/order

## Build & Run

Compile with C++17 and `-O3` optimizations:

```bash
g++ -std=c++17 -O3 -Wall -Wextra main.cpp -o order_book
./order_book
