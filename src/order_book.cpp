#include "order_book.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace {
OrderId next_order_id = 1;
}

OrderId create_order_id() {
    return next_order_id++;
}

Order::Order(
    OrderSide side,
    OrderType type,
    Price price,
    Quantity quantity,
    OrderId id)
    : id_{id},
      side_{side},
      type_{type},
      price_{price},
      initial_quantity_{quantity},
      remaining_quantity_{quantity} {}

OrderId Order::get_id() const {
    return id_;
}

OrderSide Order::get_side() const {
    return side_;
}

OrderType Order::get_type() const {
    return type_;
}

Price Order::get_price() const {
    return price_;
}

Quantity Order::get_quantity() const {
    return initial_quantity_;
}

Quantity Order::get_remaining_quantity() const {
    return remaining_quantity_;
}

Quantity Order::get_filled_quantity() const {
    return initial_quantity_ - remaining_quantity_;
}

void Order::reduce_quantity(Quantity amount) {
    if (amount <= 0 || amount > remaining_quantity_) {
        throw std::invalid_argument("Invalid quantity reduction");
    }

    remaining_quantity_ -= amount;
}

bool is_valid(const Order& order) {
    return order.get_id() != 0 &&
           order.get_price() > 0 &&
           order.get_quantity() > 0;
}

void add_remaining_order(const Order& order, Quantity remaining_quantity) {
    if (order.get_side()==OrderSide::buy){
        if (remaining_quantity == 0 ||
            order.get_type() != OrderType::good_till_cancelled) {
            return;
        }

        Order remaining_order(
            OrderSide::buy,
            order.get_type(),
            order.get_price(),
            remaining_quantity,
            order.get_id());

        buy_orders[order.get_price()].push_back(remaining_order);
    }else{
        if (remaining_quantity == 0 ||order.get_type() != OrderType::good_till_cancelled) {
        return;
    }

    Order remaining_order(
        OrderSide::sell,
        order.get_type(),
        order.get_price(),
        remaining_quantity,
        order.get_id());

    sell_orders[order.get_price()].push_back(remaining_order);

    }
}

BuyBook buy_orders;
SellBook sell_orders;

std::vector<Trade> match_buy_order(const Order& buy_order) {
    std::vector<Trade> trades;
    Quantity remaining_quantity = buy_order.get_quantity();

    for (auto it = sell_orders.begin();
         it != sell_orders.end() && remaining_quantity > 0;) {
        Price sell_price = it->first;
        auto& orders = it->second;

        if (sell_price > buy_order.get_price()) {
            break;
        }

        while (!orders.empty() && remaining_quantity > 0) {
            Order& sell_order = orders.front();
            Quantity fill_quantity = std::min(
                remaining_quantity,
                sell_order.get_remaining_quantity());

            trades.push_back({
                buy_order.get_id(),
                sell_order.get_id(),
                sell_price,
                fill_quantity});

            remaining_quantity -= fill_quantity;
            sell_order.reduce_quantity(fill_quantity);

            if (sell_order.get_remaining_quantity() == 0) {
                orders.pop_front();
            }
        }

        if (orders.empty()) {
            it = sell_orders.erase(it);
        } else {
            ++it;
        }
    }
    add_remaining_order(buy_order, remaining_quantity);
    return trades;
}

std::vector<Trade> match_sell_order(const Order& sell_order) {
    std::vector<Trade> trades;
    Quantity remaining_quantity = sell_order.get_quantity();

    for (auto it = buy_orders.begin();
         it != buy_orders.end() && remaining_quantity > 0;) {
        Price buy_price = it->first;
        auto& orders = it->second;

        if (buy_price < sell_order.get_price()) {
            break;
        }

        while (!orders.empty() && remaining_quantity > 0) {
            Order& buy_order = orders.front();
            Quantity fill_quantity = std::min(
                remaining_quantity,
                buy_order.get_remaining_quantity());

            trades.push_back({
                buy_order.get_id(),
                sell_order.get_id(),
                buy_price,
                fill_quantity});

            remaining_quantity -= fill_quantity;
            buy_order.reduce_quantity(fill_quantity);

            if (buy_order.get_remaining_quantity() == 0) {
                orders.pop_front();
            }
        }

        if (orders.empty()) {
            it = buy_orders.erase(it);
        } else {
            ++it;
        }
    }
    add_remaining_order(sell_order, remaining_quantity);
    return trades;
}

bool can_fill_order(const Order& incoming_order) {
    Quantity remaining_quantity = incoming_order.get_quantity();

    if (incoming_order.get_side() == OrderSide::buy) {
        for (const auto& [sell_price, orders] : sell_orders) {
            if (sell_price > incoming_order.get_price()) {
                break;
            }

            for (const auto& sell_order : orders) {
                remaining_quantity -= sell_order.get_remaining_quantity();

                if (remaining_quantity <= 0) {
                    return true;
                }
            }
        }
    } else {
        for (const auto& [buy_price, orders] : buy_orders) {
            if (buy_price < incoming_order.get_price()) {
                break;
            }

            for (const auto& buy_order : orders) {
                remaining_quantity -= buy_order.get_remaining_quantity();

                if (remaining_quantity <= 0) {
                    return true;
                }
            }
        }
    }
    return false;
}

std::vector<Trade> add_order(const Order& order) {
    if (!is_valid(order)) {
        std::cerr << "Invalid order\n";
        return {};
    }

    if (order.get_type() == OrderType::fill_or_kill &&
        !can_fill_order(order)) {
        return {};
    }

    if (order.get_side() == OrderSide::buy) {
        return match_buy_order(order);
    }
    if (order.get_side() == OrderSide::sell) {
        return match_sell_order(order);
    }

    return {};
}
