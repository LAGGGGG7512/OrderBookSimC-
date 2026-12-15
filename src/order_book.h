#pragma once

#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <vector>

using Price = std::int64_t;
using Quantity = std::int64_t;
using OrderId = std::int64_t;

enum class OrderType {
    fill_or_kill,
    immediate_or_cancel,
    good_till_cancelled,
};

enum class OrderSide {
    buy,
    sell,
};

enum class OrderStatus {
    rejected,
    resting,
    partially_filled,
    filled,
    cancelled
};

class OrderResult {
public:
    OrderResult(
        OrderId order_id,
        OrderStatus status,
        Quantity original_quantity,
        Quantity filled_quantity,
        Quantity remaining_quantity);

    OrderId get_order_id() const;
    OrderStatus get_status() const;
    Quantity get_original_quantity() const;
    Quantity get_filled_quantity() const;
    Quantity get_remaining_quantity() const;

    void update(
        OrderStatus status,
        Quantity filled_quantity,
        Quantity remaining_quantity);

private:
    OrderId order_id_;
    OrderStatus status_;
    Quantity original_quantity_;
    Quantity filled_quantity_;
    Quantity remaining_quantity_;
};

OrderId create_order_id();

class Order {
public:
    Order(
        OrderSide side,
        OrderType type,
        Price price,
        Quantity quantity,
        OrderId id = create_order_id());

    OrderId get_id() const;
    OrderSide get_side() const;
    OrderType get_type() const;
    Price get_price() const;
    Quantity get_quantity() const;
    Quantity get_remaining_quantity() const;
    Quantity get_filled_quantity() const;

    void reduce_quantity(Quantity amount);
    void cancel_order();

private:
    OrderId id_;
    OrderSide side_;
    OrderType type_;
    Price price_;
    Quantity initial_quantity_;
    Quantity remaining_quantity_;
};

struct Trade {
    OrderId buy_order_id;
    OrderId sell_order_id;
    Price price;
    Quantity quantity;
};

using BuyBook = std::map<Price, std::deque<Order>, std::greater<Price>>;
using SellBook = std::map<Price, std::deque<Order>>;
using OrderResults = std::vector<OrderResult>;

bool is_valid(const Order& order);

class OrderBook {
public:
    std::vector<Trade> add_order(const Order& order);
    const OrderResults& get_order_results() const;
    const std::vector<Trade>& get_trades() const;
    const BuyBook& get_buy_book() const;
    const SellBook& get_sell_book() const;
    std::size_t get_buy_order_count() const;
    std::size_t get_sell_order_count() const;

private:
    void add_remaining_order(const Order& order, Quantity remaining_quantity);
    void ensure_order_result(const Order& order, OrderStatus initial_status);
    void update_order_status(
        OrderId order_id,
        OrderStatus status,
        Quantity filled_quantity,
        Quantity remaining_quantity);
    void set_order_status(const Order& order, OrderStatus status);
    bool can_fill_order(const Order& incoming_order) const;
    std::vector<Trade> match_buy_order(const Order& buy_order);
    std::vector<Trade> match_sell_order(const Order& sell_order);

    BuyBook buy_orders_;
    SellBook sell_orders_;
    OrderResults order_results_;
    std::vector<Trade> all_trades_;
};
