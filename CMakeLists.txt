cmake_minimum_required(VERSION 3.20)

project(BroadridgeTask LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Boost CONFIG REQUIRED)
find_package(OpenSSL CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(GTest CONFIG REQUIRED)
find_package(Threads REQUIRED)

add_executable(binance_market_data
    src/main.cpp
    src/config/config.cpp
    src/parser/trade_parser.cpp
    src/aggregation/aggregator.cpp
    src/output/output_writer.cpp
)

target_include_directories(binance_market_data
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(binance_market_data
    PRIVATE
        boost::boost
        openssl::openssl
        nlohmann_json::nlohmann_json
        Threads::Threads
)

enable_testing()

add_executable(unit_tests
    tests/aggregator_test.cpp
    tests/parser_test.cpp
    src/aggregation/aggregator.cpp
    src/parser/trade_parser.cpp
)

target_include_directories(unit_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(unit_tests
    PRIVATE
        GTest::gtest_main
        nlohmann_json::nlohmann_json
)

include(GoogleTest)

gtest_discover_tests(unit_tests)