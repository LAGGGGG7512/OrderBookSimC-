cmake_minimum_required(VERSION 3.20)

project(OrderBookSimCXX LANGUAGES CXX)

# Shared library sources used by both executables
set(ORDER_BOOK_SOURCES
    src/order_book.cpp
    src/json_exporter.cpp
)

# Original console test executable
add_executable(order_book
    ${ORDER_BOOK_SOURCES}
    src/main.cpp
)

# GUI demo: runs a simulation and dumps JSON for the web GUI
add_executable(gui_demo
    ${ORDER_BOOK_SOURCES}
    src/gui_demo.cpp
)

foreach(target order_book gui_demo)
    target_compile_features(${target} PRIVATE cxx_std_20)
    if (MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()
