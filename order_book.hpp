#pragma once

#include <iostream>
#include <map>
#include <deque>
#include <unordered_map>
#include <string>
#include <iomanip>
#include <cstdint>

enum class Side { Buy, Sell };

struct Order {
    uint64_t id;
    Side side;
    double price;
    uint32_t quantity;
};

class OrderBook {
private:
    // Bids: Highest price at the top (std::greater)
    std::map<double, std::deque<Order>, std::greater<double>> bids_;
    // Asks: Lowest price at the top (default std::less)
    std::map<double, std::deque<Order>> asks_;
    // Fast O(1) lookup to track active order IDs and their side/price for cancellation
    std::unordered_map<uint64_t, std::pair<Side, double>> order_index_; 
    bool verbose_ = true;

    void match() {
        while (!bids_.empty() && !asks_.empty()) {
            auto best_bid_it = bids_.begin();
            auto best_ask_it = asks_.begin();

            double best_bid_price = best_bid_it->first;
            double best_ask_price = best_ask_it->first;

            // Stop if highest buyer is offering less than lowest seller wants
            if (best_bid_price < best_ask_price) {
                break;
            }

            auto& bid_queue = best_bid_it->second;
            auto& ask_queue = best_ask_it->second;

            Order& bid_order = bid_queue.front();
            Order& ask_order = ask_queue.front();

            // Execute at the resting (older) order's price; here we use the ask price
            uint32_t traded_qty = std::min(bid_order.quantity, ask_order.quantity);
            double exec_price = ask_order.price;
if (verbose_) {
                std::cout << "[TRADE] Buy Order #" << bid_order.id
                          << " matched with Sell Order #" << ask_order.id
                          << " | Qty: " << traded_qty
                          << " @ $" << std::fixed << std::setprecision(2) << exec_price << "\n";
            }
            bid_order.quantity -= traded_qty;
            ask_order.quantity -= traded_qty;

            if (bid_order.quantity == 0) {
                order_index_.erase(bid_order.id);
                bid_queue.pop_front();
                if (bid_queue.empty()) {
                    bids_.erase(best_bid_it);
                }
            }

            if (ask_order.quantity == 0) {
                order_index_.erase(ask_order.id);
                ask_queue.pop_front();
                if (ask_queue.empty()) {
                    asks_.erase(best_ask_it);
                }
            }
        }
    }

public:
explicit OrderBook(bool verbose = true) : verbose_(verbose) {}
    void addOrder(uint64_t id, Side side, double price, uint32_t quantity) {
        if (quantity == 0 || order_index_.count(id)) return;

        Order order{id, side, price, quantity};
        order_index_[id] = {side, price};

        if (side == Side::Buy) {
            bids_[price].push_back(order);
        } else {
            asks_[price].push_back(order);
        }

        // Immediately check if this new order crosses the spread
        match();
    }

    bool cancelOrder(uint64_t id) {
        auto idx_it = order_index_.find(id);
        if (idx_it == order_index_.end()) {
            return false;
        }

        Side side = idx_it->second.first;
        double price = idx_it->second.second;

        if (side == Side::Buy) {
            auto level_it = bids_.find(price);
            if (level_it != bids_.end()) {
                auto& q = level_it->second;
                for (auto it = q.begin(); it != q.end(); ++it) {
                    if (it->id == id) {
                        q.erase(it);
                        break;
                    }
                }
                if (q.empty()) bids_.erase(level_it);
            }
        } else {
            auto level_it = asks_.find(price);
            if (level_it != asks_.end()) {
                auto& q = level_it->second;
                for (auto it = q.begin(); it != q.end(); ++it) {
                    if (it->id == id) {
                        q.erase(it);
                        break;
                    }
                }
                if (q.empty()) asks_.erase(level_it);
            }
        }

        order_index_.erase(idx_it);
        std::cout << "[CANCEL] Order #" << id << " removed from book.\n";
        return true;
    }

    void printBook() const {
        std::cout << "\n========== LIMIT ORDER BOOK ==========\n";
        std::cout << "--- ASKS (Sellers: Lowest First) ---\n";
        if (asks_.empty()) {
            std::cout << "  (empty)\n";
        } else {
            // Print asks in reverse so highest ask is on top and lowest ask is near the spread
            for (auto it = asks_.rbegin(); it != asks_.rend(); ++it) {
                uint32_t total_qty = 0;
                for (const auto& o : it->second) total_qty += o.quantity;
                std::cout << "  $" << std::fixed << std::setprecision(2) << it->first
                          << " | Qty: " << total_qty
                          << " (" << it->second.size() << " orders)\n";
            }
        }

        std::cout << "-------------- SPREAD ----------------\n";
        std::cout << "--- BIDS (Buyers: Highest First) ---\n";
        if (bids_.empty()) {
            std::cout << "  (empty)\n";
        } else {
            for (const auto& [price, queue] : bids_) {
                uint32_t total_qty = 0;
                for (const auto& o : queue) total_qty += o.quantity;
                std::cout << "  $" << std::fixed << std::setprecision(2) << price
                          << " | Qty: " << total_qty
                          << " (" << queue.size() << " orders)\n";
            }
        }
        std::cout << "======================================\n\n";
    }
};
