#include "order_book.h"

#include <cassert>
#include <iostream>
#include <random>
#include <stdexcept>

namespace {
const OrderResult& result_for(
    const OrderBook& book,
    OrderId order_id) {
    for (const OrderResult& result : book.get_order_results()) {
        if (result.get_order_id() == order_id) {
            return result;
        }
    }

    assert(false);
    throw std::logic_error("Order result not found");
}

void test_ioc_residual_is_cancelled() {
    OrderBook book;
    book.add_order(Order(
        OrderSide::sell,
        OrderType::good_till_cancelled,
        100,
        40));

    Order ioc(
        OrderSide::buy,
        OrderType::immediate_or_cancel,
        100,
        100);
    const std::vector<Trade> trades = book.add_order(ioc);
    const OrderResult& result = result_for(book, ioc.get_id());

    assert(trades.size() == 1);
    assert(result.get_status() == OrderStatus::cancelled);
    assert(result.get_filled_quantity() == 40);
    assert(result.get_remaining_quantity() == 60);
    assert(book.get_buy_order_count() == 0);
}

void run_randomized_tests() {
    std::mt19937 generator(20261027);
    std::uniform_int_distribution<int> side_distribution(0, 1);
    std::uniform_int_distribution<int> type_distribution(0, 2);
    std::uniform_int_distribution<int> price_distribution(95, 105);
    std::uniform_int_distribution<int> quantity_distribution(1, 50);

    for (int run = 0; run < 100; ++run) {
        OrderBook book;

        for (int index = 0; index < 100; ++index) {
            const OrderSide side = side_distribution(generator) == 0
                ? OrderSide::buy
                : OrderSide::sell;
            const OrderType type =
                static_cast<OrderType>(type_distribution(generator));
            const Order order(
                side,
                type,
                price_distribution(generator),
                quantity_distribution(generator));

            book.add_order(order);
            const OrderResult& result = result_for(book, order.get_id());

            assert(result.get_original_quantity() == order.get_quantity());
            assert(result.get_filled_quantity() >= 0);
            assert(result.get_remaining_quantity() >= 0);
            assert(
                result.get_filled_quantity() +
                result.get_remaining_quantity() ==
                result.get_original_quantity());

            if (type == OrderType::immediate_or_cancel) {
                assert(result.get_status() == OrderStatus::filled ||
                       result.get_status() == OrderStatus::cancelled);
            }

            if (type == OrderType::fill_or_kill) {
                assert(result.get_status() == OrderStatus::filled ||
                       result.get_status() == OrderStatus::rejected);
            }
        }
    }
}
}

int main() {
    test_ioc_residual_is_cancelled();
    run_randomized_tests();
    std::cout << "IOC and randomized order-book tests passed.\n";
    return 0;
}
