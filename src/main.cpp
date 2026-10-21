#include "order_book.h"

#include <iostream>
#include <vector>

namespace {
void print_trades(const std::vector<Trade>& trades) {
    std::cout << "Trades generated: " << trades.size() << '\n';

    for (const Trade& trade : trades) {
        std::cout << "  Buy ID: " << trade.buy_order_id
                  << ", Sell ID: " << trade.sell_order_id
                  << ", Price: " << trade.price
                  << ", Quantity: " << trade.quantity << '\n';
    }
}

void reset_order_book() {
    sell_orders.clear();
    buy_orders.clear();
}
}

int main() {
    std::cout << "Test 1: buy order matches multiple sell orders\n";
    reset_order_book();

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
    reset_order_book();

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
    reset_order_book();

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
    reset_order_book();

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