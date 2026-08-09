#pragma once

#include <cstdint>
#include <string>

struct Trade
{
    std::string symbol;
    long double price;
    long double quantity;
    std::uint64_t timestamp;
};