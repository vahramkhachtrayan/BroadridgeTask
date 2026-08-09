#pragma once

#include "model/trade.hpp"

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

struct Stats
{
    std::uint64_t trades = 0;
    long double volume = 0;
    long double minPrice = 0;
    long double maxPrice = 0;
};

struct WindowResult
{
    std::uint64_t windowStart;
    std::string symbol;
    Stats stats;
};

class Aggregator
{
public:
    explicit Aggregator(std::uint64_t windowMs);

    void addTrade(const Trade& trade);

    std::vector<WindowResult> takeClosedWindows(std::uint64_t nowMs);

    std::uint64_t lateTrades() const;

private:
    std::uint64_t windowMs_;
    std::uint64_t flushedThroughMs_ = 0;
    std::uint64_t lateTrades_ = 0;

    std::map<std::pair<std::uint64_t, std::string>, Stats> data_;
};