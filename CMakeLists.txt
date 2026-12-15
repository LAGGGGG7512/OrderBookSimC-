cmake_minimum_required(VERSION 3.20)

project(OrderBookSimCXX LANGUAGES CXX)

add_executable(main
    src/order_book.cpp
    src/main.cpp
)

target_compile_features(main PRIVATE cxx_std_20)

if (MSVC)
    target_compile_options(main PRIVATE /W4 /permissive-)
else()
    target_compile_options(main PRIVATE -Wall -Wextra -Wpedantic)
endif()
