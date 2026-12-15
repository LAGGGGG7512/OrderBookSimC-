cmake_minimum_required(VERSION 3.20)

project(OrderBookSimCXX LANGUAGES CXX)

add_executable(order_book
    src/order_book.cpp
    src/main.cpp
)

target_compile_features(order_book PRIVATE cxx_std_20)

if (MSVC)
    target_compile_options(order_book PRIVATE /W4 /permissive-)
else()
    target_compile_options(order_book PRIVATE -Wall -Wextra -Wpedantic)
endif()
