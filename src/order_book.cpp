#include <iostream>
#include <map>
#include <set>
#include <list>
#include <cmath>
#include <ctime>
#include <deque>
#include <vector>
#include <algorithm>
#include <string>
#include <queue>
#include <format>
#include <tuple>
#include <optional>
#include <variant>
#include <memory>
#include <limits>
#include <cstdint>

enum class OrderType {
    fill_or_kill,
    immediate_or_cancel,
    good_till_cancelled,
};
enum class OrderSide {
    buy,
    sell,
};

using Price = int64_t;
using Quantity = int64_t;
using OrderId = int64_t;

static OrderId next_order_id = 1;
OrderId create_order_id() {
    return next_order_id++;
}

class Order{
    public: 
    Order(OrderSide side, OrderType type, Price price, Quantity quantity, OrderId id = create_order_id())
        : 
        id_{id},
        side_{side}, 
        type_{type}, 
        price_{price}, 
        initialQuantity_{quantity},
        remainingQuantity_{quantity}
    {}
    OrderId get_id() const { 
        return id_; 
    }
    OrderSide get_side() const { 
        return side_; 
    }
    OrderType get_type() const { 
        return type_; 
    }
    Price get_price() const { 
        return price_; 
    }
    Quantity get_quantity() const { 
        return initialQuantity_; 
    }
    Quantity get_remaining_quantity() const { 
        return remainingQuantity_; 
    }
    Quantity get_filled_quantity() const { 
        return initialQuantity_ - remainingQuantity_; 
    }
    
    void reduce_quantity(Quantity amount) {
        if (amount <= remainingQuantity_) {
            remainingQuantity_ -= amount;
        }
    }


    private:
    Quantity initialQuantity_;
    Quantity remainingQuantity_;
    OrderId id_;
    OrderSide side_;
    OrderType type_;
    Price price_;
    Quantity quantity_;
};
//validate order
bool is_valid(const Order& order) {
    if (order.get_id() == 0) {
        return false;
    }

    if (order.get_price() <= 0) {
        return false;
    }

    if (order.get_quantity() <= 0) {
        return false;
    }

    return true;
};
std::map<Price, std::deque<Order>, std::greater<Price>> buy_orders;
std::map<Price, std::deque<Order>> sell_orders;
struct Trade {
    OrderId buy_order_id;
    OrderId sell_order_id;
    Price price;
    Quantity quantity;
};

std::vector<Trade> match_buy_order(const Order& buy_order) {
    std::vector<Trade> trades;
    Quantity remaining_quantity = buy_order.get_quantity();
    for (auto it = sell_orders.begin(); it != sell_orders.end() && remaining_quantity > 0; ) {
        Price sell_price = it->first;
        auto& orders = it->second;

        if (sell_price > buy_order.get_price()) {
            break; // No more matching orders
        }

        while (!orders.empty() && remaining_quantity > 0) {
            Order& sell_order = orders.front();
            Quantity fill_quantity = std::min(remaining_quantity, sell_order.get_remaining_quantity());

            trades.push_back({buy_order.get_id(), sell_order.get_id(), sell_price, fill_quantity});
            remaining_quantity -= fill_quantity;
            sell_order.reduce_quantity(fill_quantity);

            if (sell_order.get_remaining_quantity() == 0) {
                orders.pop_front(); // Remove filled order
            }
        }

        if (orders.empty()) {
            it = sell_orders.erase(it); // Remove empty price level
        } else {
            ++it;
        }
    }

    return trades;
}

std::vector<Trade> match_sell_order(const Order& sell_order) {
    std::vector<Trade> trades;
    Quantity remaining_quantity = sell_order.get_quantity();

    for (auto it = buy_orders.begin(); it != buy_orders.end() && remaining_quantity > 0; ) {
        Price buy_price = it->first;
        auto& orders = it->second;

        if (buy_price < sell_order.get_price()) {
            break; // No more matching orders
        }

        while (!orders.empty() && remaining_quantity > 0) {
            Order& buy_order = orders.front();
            Quantity fill_quantity = std::min(remaining_quantity, buy_order.get_remaining_quantity());

            trades.push_back({buy_order.get_id(), sell_order.get_id(), buy_price, fill_quantity});
            remaining_quantity -= fill_quantity;
            buy_order.reduce_quantity(fill_quantity);

            if (buy_order.get_remaining_quantity() == 0) {
                orders.pop_front(); // Remove filled order
            }
        }

        if (orders.empty()) {
            it = buy_orders.erase(it); // Remove empty price level
        } else {
            ++it;
        }
    }

    return trades;
}

bool can_fill_order(const Order& incommingOrder) {
    Quantity remaining_quantity = incommingOrder.get_quantity();

    for (const auto& [sell_price, orders] : sell_orders) {
        // Sellers above the buyer's maximum price cannot be used.
        if (sell_price > incommingOrder.get_price()) {
            return false;
        }

        for (const auto& sell_order : orders) {
            if (sell_order.get_quantity() >= remaining_quantity && sell_order.get_side()== OrderSide::sell) {
                return true;
            }
        }
    }
    for (const auto& [buy_price, orders]: buy_orders) {
        // Buyers below the seller's minimum price cannot be used.
        if (buy_price < incommingOrder.get_price()) {
            return false;
        }
        for (const auto& buy_order : orders) {
            if (buy_order.get_quantity() >= remaining_quantity && buy_order.get_side()== OrderSide::buy) {
                return true;
            }
        }
    }

    return false;
}

std::vector<Trade> add_order(const Order& order) {
    if (!is_valid(order)) {
        std::cerr << "Invalid order\n";
        return{};
    }
    if (order.get_type() == OrderType::fill_or_kill && !can_fill_order(order)) {
        return {};
    }
    std::vector<Trade> trades;
    if (order.get_side() == OrderSide::buy){
        trades=match_buy_order(order);
    }
    else{
        trades=match_sell_order(order);
    }
    return trades;
};



int main() {
    auto print_trades = [](const std::vector<Trade>& trades) {
        std::cout << "Trades generated: " << trades.size() << '\n';

        for (const Trade& trade : trades) {
            std::cout << "  Buy ID: " << trade.buy_order_id
                      << ", Sell ID: " << trade.sell_order_id
                      << ", Price: " << trade.price
                      << ", Quantity: " << trade.quantity << '\n';
        }
    };

    std::cout << "Test 1: buy order matches multiple sell orders\n";
    sell_orders.clear();
    buy_orders.clear();

    Order sell_one(
        OrderSide::sell,
        OrderType::good_till_cancelled,
        100,
        40);
    Order sell_two(
        OrderSide::sell,
        OrderType::good_till_cancelled,
        101,
        30);

    sell_orders[sell_one.get_price()].push_back(sell_one);
    sell_orders[sell_two.get_price()].push_back(sell_two);

    Order buy_one(
        OrderSide::buy,
        OrderType::immediate_or_cancel,
        101,
        100);
    print_trades(add_order(buy_one));

    std::cout << "\nTest 2: sell order matches multiple buy orders\n";
    sell_orders.clear();
    buy_orders.clear();

    Order buy_two(
        OrderSide::buy,
        OrderType::good_till_cancelled,
        101,
        25);
    Order buy_three(
        OrderSide::buy,
        OrderType::good_till_cancelled,
        100,
        35);

    buy_orders[buy_two.get_price()].push_back(buy_two);
    buy_orders[buy_three.get_price()].push_back(buy_three);

    Order sell_three(
        OrderSide::sell,
        OrderType::immediate_or_cancel,
        100,
        50);
    print_trades(add_order(sell_three));

    std::cout << "\nTest 3: FOK order can be filled\n";
    sell_orders.clear();
    buy_orders.clear();

    Order sell_four(
        OrderSide::sell,
        OrderType::good_till_cancelled,
        99,
        50);
    sell_orders[sell_four.get_price()].push_back(sell_four);

    Order buy_four(
        OrderSide::buy,
        OrderType::fill_or_kill,
        100,
        50);
    print_trades(add_order(buy_four));

    std::cout << "\nTest 4: FOK order cannot be filled\n";
    sell_orders.clear();
    buy_orders.clear();

    Order sell_five(
        OrderSide::sell,
        OrderType::good_till_cancelled,
        99,
        40);
    sell_orders[sell_five.get_price()].push_back(sell_five);

    Order buy_five(
        OrderSide::buy,
        OrderType::fill_or_kill,
        100,
        50);
    print_trades(add_order(buy_five));

    return 0;
}
