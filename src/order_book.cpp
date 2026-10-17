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
std::map<Price, std::deque<Order>, std::greater<Price>> buy_orders;
std::map<Price, std::deque<Order>> sell_orders;

bool can_fill_buy_order(const Order& buy_order) {
    Quantity remaining_quantity = buy_order.get_quantity();

    for (const auto& [sell_price, orders] : sell_orders) {
        // Sellers above the buyer's maximum price cannot be used.
        if (sell_price > buy_order.get_price()) {
            break;
        }

        for (const auto& sell_order : orders) {
            if (sell_order.get_quantity() >= remaining_quantity) {
                return true;
            }

            remaining_quantity -= sell_order.get_quantity();
        }
    }

    return false;
}
bool can_fill_sell_order(const Order& sell_order) {
    Quantity remaining_quantity = sell_order.get_quantity();

    for (const auto& [buy_price, orders] : buy_orders) {
        // buy_orders is sorted highest to lowest.
        if (buy_price < sell_order.get_price()) {
            break;
        }

        for (const auto& buy_order : orders) {
            if (buy_order.get_quantity() >= remaining_quantity) {
                return true;
            }

            remaining_quantity -= buy_order.get_quantity();
        }
    }

    return false;
};
struct Trade {
    OrderId buy_order_id;
    OrderId sell_order_id;
    Price price;
    Quantity quantity;
};
std::vector<Trade> match_buy_order(Order order){
    std::vector<Trade> trades;
    Quantity remaining_quantity = order.get_remaining_quantity();
    for (auto sell_level = sell_orders.begin(); sell_level != sell_orders.end() && remaining_quantity > 0;) {
        const Price sell_price = sell_level->first;
        if (sell_price > order.get_price()) {
            break;
        }
        auto& correct_sell_price_orders = sell_level->second;
        for (auto sell_order = correct_sell_price_orders.begin(); sell_order != correct_sell_price_orders.end() && remaining_quantity > 0;) {
        } 
    }
};
std::vector<Trade> match_sell_order(Order order){
    std::vector<Trade> trades;
    
};
std::vector<Trade> add_order(const Order& order) {
    if (!is_valid(order)) {
        std::cerr << "Invalid order\n";
        return {};
    }

    if (order.get_type() == OrderType::fill_or_kill) {
        if (order.get_side() == OrderSide::buy) {
            if (!can_fill_buy_order(order)) {
                return {};
            }

            return match_buy_order(order);
        }

        if (!can_fill_sell_order(order)) {
            return {};
        }

        return match_sell_order(order);
    }

    if (order.get_type() == OrderType::immediate_or_cancel) {
        if (order.get_side() == OrderSide::buy) {
            return match_buy_order(order);
        }

        return match_sell_order(order);
    }

    if (order.get_type() == OrderType::good_till_cancelled) {
        if (order.get_side() == OrderSide::buy) {
            auto trades = match_buy_order(order);

            // Store the leftover quantity here.
            return trades;
        }

        auto trades = match_sell_order(order);

        // Store the leftover quantity here.
        return trades;
    }

    return {};
};



int main() {
    return 0;
}