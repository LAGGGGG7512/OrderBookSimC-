#pragma once

#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <vector>

enum class OrderType {
    fill_or_kill,
    immediate_or_cancel,
    good_till_cancelled,
};

enum class OrderSide {
    buy,
    sell,
};

using Price = std::int64_t;
using Quantity = std::int64_t;
using OrderId = std::int64_t;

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
void add_remaining_order(const Order& order, Quantity remaining_quantity);

using BuyBook = std::map<Price, std::deque<Order>, std::greater<Price>>;
using SellBook = std::map<Price, std::deque<Order>>;

extern BuyBook buy_orders;
extern SellBook sell_orders;

bool is_valid(const Order& order);
std::vector<Trade> match_buy_order(const Order& buy_order);
std::vector<Trade> match_sell_order(const Order& sell_order);
bool can_fill_order(const Order& incoming_order);
std::vector<Trade> add_order(const Order& order);
