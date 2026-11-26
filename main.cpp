#include "order_book.hpp"
#include <chrono>
#include <random>

int main() {
    OrderBook lob;

    std::cout << "1. Adding resting liquidity to the book...\n";
    lob.addOrder(101, Side::Sell, 100.50, 50);
    lob.addOrder(102, Side::Sell, 100.25, 30);
    lob.addOrder(103, Side::Buy,   99.75, 40);
    lob.addOrder(104, Side::Buy,   99.50, 60);
    lob.printBook();

    std::cout << "2. Submitting an aggressive Buy order for 45 shares @ $100.50...\n";
    // Should match 30 shares @ $100.25 first (best price), then 15 shares @ $100.50!
    lob.addOrder(105, Side::Buy, 100.50, 45);
    lob.printBook();

    std::cout << "3. Cancelling resting Buy order #104...\n";
    lob.cancelOrder(104);
    lob.printBook();

    // High-throughput benchmark: 100,000 random orders
    std::cout << "4. Running 100,000-order throughput benchmark...\n";
   OrderBook bench_lob(false);
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> side_dist(0, 1);
    std::uniform_int_distribution<int> price_dist(9900, 10100); // $99.00 to $101.00
    std::uniform_int_distribution<uint32_t> qty_dist(1, 100);

    constexpr uint64_t NUM_ORDERS = 100000;
    auto start = std::chrono::high_resolution_clock::now();

    for (uint64_t id = 1; id <= NUM_ORDERS; ++id) {
        Side s = (side_dist(rng) == 0) ? Side::Buy : Side::Sell;
        double p = price_dist(rng) / 100.0;
        uint32_t q = qty_dist(rng);
        bench_lob.addOrder(id, s, p, q);
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration_us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    double orders_per_sec = (NUM_ORDERS * 1e6) / duration_us;
    double avg_latency_ns = (duration_us * 1000.0) / NUM_ORDERS;

    std::cout << "Processed " << NUM_ORDERS << " orders in " << duration_us << " us\n";
    std::cout << "Throughput:  " << std::fixed << std::setprecision(0) << orders_per_sec << " orders/sec\n";
    std::cout << "Avg Latency: " << std::fixed << std::setprecision(1) << avg_latency_ns << " ns/order\n";

    return 0;
}