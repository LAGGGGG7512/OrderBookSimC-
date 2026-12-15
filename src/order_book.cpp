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

OrderResult::OrderResult(
    OrderId order_id,
    OrderStatus status,
    Quantity original_quantity,
    Quantity filled_quantity,
    Quantity remaining_quantity)
    : order_id_{order_id},
      status_{status},
      original_quantity_{original_quantity},
      filled_quantity_{filled_quantity},
      remaining_quantity_{remaining_quantity} {}

OrderId OrderResult::get_order_id() const {
    return order_id_;
}

OrderStatus OrderResult::get_status() const {
    return status_;
}

Quantity OrderResult::get_original_quantity() const {
    return original_quantity_;
}

Quantity OrderResult::get_filled_quantity() const {
    return filled_quantity_;
}

Quantity OrderResult::get_remaining_quantity() const {
    return remaining_quantity_;
}

void OrderResult::update(
    OrderStatus status,
    Quantity filled_quantity,
    Quantity remaining_quantity) {
    status_ = status;
    filled_quantity_ = filled_quantity;
    remaining_quantity_ = remaining_quantity;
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

const OrderResults& OrderBook::get_order_results() const {
    return order_results_;
}

std::size_t OrderBook::get_buy_order_count() const {
    std::size_t count = 0;
    for (const auto& [price, orders] : buy_orders_) {
        count += orders.size();
    }
    return count;
}

std::size_t OrderBook::get_sell_order_count() const {
    std::size_t count = 0;
    for (const auto& [price, orders] : sell_orders_) {
        count += orders.size();
    }
    return count;
}

const std::vector<Trade>& OrderBook::get_trades() const {
    return all_trades_;
}

const BuyBook& OrderBook::get_buy_book() const {
    return buy_orders_;
}

const SellBook& OrderBook::get_sell_book() const {
    return sell_orders_;
}

void OrderBook::add_remaining_order(
    const Order& order,
    Quantity remaining_quantity) {
    if (remaining_quantity == 0 ||
        order.get_type() != OrderType::good_till_cancelled) {
        return;
    }

    Order remaining_order = order;
    const Quantity already_filled =
        order.get_quantity() - remaining_quantity;
    if (already_filled > 0) {
        remaining_order.reduce_quantity(already_filled);
    }

    if (order.get_side() == OrderSide::buy) {
        buy_orders_[order.get_price()].push_back(remaining_order);
    } else {
        sell_orders_[order.get_price()].push_back(remaining_order);
    }
}

void OrderBook::ensure_order_result(
    const Order& order,
    OrderStatus initial_status) {
    for (const OrderResult& result : order_results_) {
        if (result.get_order_id() == order.get_id()) {
            return;
        }
    }

    order_results_.emplace_back(
        order.get_id(),
        initial_status,
        order.get_quantity(),
        order.get_filled_quantity(),
        order.get_remaining_quantity());
}

void OrderBook::update_order_status(
    OrderId order_id,
    OrderStatus status,
    Quantity filled_quantity,
    Quantity remaining_quantity) {
    for (OrderResult& result : order_results_) {
        if (result.get_order_id() == order_id) {
            result.update(status, filled_quantity, remaining_quantity);
            return;
        }
    }
}

void OrderBook::set_order_status(
    const Order& order,
    OrderStatus status) {
    ensure_order_result(order, status);
    update_order_status(
        order.get_id(),
        status,
        order.get_filled_quantity(),
        order.get_remaining_quantity());
}

std::vector<Trade> OrderBook::match_buy_order(const Order& buy_order) {
    std::vector<Trade> trades;
    Quantity remaining_quantity = buy_order.get_quantity();

    for (auto it = sell_orders_.begin();
         it != sell_orders_.end() && remaining_quantity > 0;) {
        const Price sell_price = it->first;
        auto& orders = it->second;

        if (sell_price > buy_order.get_price()) {
            break;
        }

        while (!orders.empty() && remaining_quantity > 0) {
            Order& sell_order = orders.front();
            const Quantity fill_quantity = std::min(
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
                set_order_status(sell_order, OrderStatus::filled);
                orders.pop_front();
            } else {
                set_order_status(sell_order, OrderStatus::partially_filled);
            }
        }

        if (orders.empty()) {
            it = sell_orders_.erase(it);
        } else {
            ++it;
        }
    }

    const Quantity filled_quantity =
        buy_order.get_quantity() - remaining_quantity;
    if (buy_order.get_type() == OrderType::immediate_or_cancel &&
        remaining_quantity > 0) {
        update_order_status(
            buy_order.get_id(),
            OrderStatus::cancelled,
            filled_quantity,
            remaining_quantity);
    } else {
        add_remaining_order(buy_order, remaining_quantity);
        const OrderStatus status =
            remaining_quantity == 0
                ? OrderStatus::filled
                : (filled_quantity > 0
                    ? OrderStatus::partially_filled
                    : OrderStatus::resting);
        update_order_status(
            buy_order.get_id(),
            status,
            filled_quantity,
            remaining_quantity);
    }

    return trades;
}

std::vector<Trade> OrderBook::match_sell_order(const Order& sell_order) {
    std::vector<Trade> trades;
    Quantity remaining_quantity = sell_order.get_quantity();

    for (auto it = buy_orders_.begin();
         it != buy_orders_.end() && remaining_quantity > 0;) {
        const Price buy_price = it->first;
        auto& orders = it->second;

        if (buy_price < sell_order.get_price()) {
            break;
        }

        while (!orders.empty() && remaining_quantity > 0) {
            Order& buy_order = orders.front();
            const Quantity fill_quantity = std::min(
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
                set_order_status(buy_order, OrderStatus::filled);
                orders.pop_front();
            } else {
                set_order_status(buy_order, OrderStatus::partially_filled);
            }
        }

        if (orders.empty()) {
            it = buy_orders_.erase(it);
        } else {
            ++it;
        }
    }

    const Quantity filled_quantity =
        sell_order.get_quantity() - remaining_quantity;
    if (sell_order.get_type() == OrderType::immediate_or_cancel &&
        remaining_quantity > 0) {
        update_order_status(
            sell_order.get_id(),
            OrderStatus::cancelled,
            filled_quantity,
            remaining_quantity);
    } else {
        add_remaining_order(sell_order, remaining_quantity);
        const OrderStatus status =
            remaining_quantity == 0
                ? OrderStatus::filled
                : (filled_quantity > 0
                    ? OrderStatus::partially_filled
                    : OrderStatus::resting);
        update_order_status(
            sell_order.get_id(),
            status,
            filled_quantity,
            remaining_quantity);
    }

    return trades;
}

bool OrderBook::can_fill_order(const Order& incoming_order) const {
    Quantity remaining_quantity = incoming_order.get_quantity();

    if (incoming_order.get_side() == OrderSide::buy) {
        for (const auto& [sell_price, orders] : sell_orders_) {
            if (sell_price > incoming_order.get_price()) {
                break;
            }

            for (const Order& sell_order : orders) {
                remaining_quantity -= sell_order.get_remaining_quantity();
                if (remaining_quantity <= 0) {
                    return true;
                }
            }
        }
    } else {
        for (const auto& [buy_price, orders] : buy_orders_) {
            if (buy_price < incoming_order.get_price()) {
                break;
            }

            for (const Order& buy_order : orders) {
                remaining_quantity -= buy_order.get_remaining_quantity();
                if (remaining_quantity <= 0) {
                    return true;
                }
            }
        }
    }

    return false;
}

std::vector<Trade> OrderBook::add_order(const Order& order) {
    if (!is_valid(order)) {
        std::cerr << "Invalid order\n";
        return {};
    }

    ensure_order_result(order, OrderStatus::resting);

    if (order.get_type() == OrderType::fill_or_kill &&
        !can_fill_order(order)) {
        update_order_status(
            order.get_id(),
            OrderStatus::rejected,
            0,
            order.get_quantity());
        return {};
    }

    if (order.get_side() == OrderSide::buy) {
        auto trades = match_buy_order(order);
        all_trades_.insert(all_trades_.end(), trades.begin(), trades.end());
        return trades;
    }
    auto trades = match_sell_order(order);
    all_trades_.insert(all_trades_.end(), trades.begin(), trades.end());
    return trades;
}