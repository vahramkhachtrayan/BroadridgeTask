#include "aggregation/aggregator.hpp"

#include <algorithm>
#include <iostream>

Aggregator::Aggregator(std::uint64_t windowMs)
    : windowMs_(windowMs)
{
}

void Aggregator::addTrade(const Trade& trade)
{
    const std::uint64_t windowStart =
        (trade.timestamp / windowMs_) * windowMs_;

    const std::uint64_t windowEnd =
        windowStart + windowMs_;

    if (windowEnd <= flushedThroughMs_)
    {
        ++lateTrades_;

        std::cerr
            << "Late trade dropped: "
            << trade.symbol
            << " timestamp=" << trade.timestamp
            << '\n';

        return;
    }

    const auto key =
        std::make_pair(windowStart, trade.symbol);

    auto& stats = data_[key];

    if (stats.trades == 0)
    {
        stats.minPrice = trade.price;
        stats.maxPrice = trade.price;
    }
    else
    {
        stats.minPrice =
            std::min(stats.minPrice, trade.price);

        stats.maxPrice =
            std::max(stats.maxPrice, trade.price);
    }

    ++stats.trades;

    stats.volume +=
        trade.price * trade.quantity;
}

std::vector<WindowResult>
Aggregator::takeClosedWindows(std::uint64_t nowMs)
{
    std::vector<WindowResult> result;

    auto it = data_.begin();

    while (it != data_.end())
    {
        const std::uint64_t windowStart =
            it->first.first;

        const std::uint64_t windowEnd =
            windowStart + windowMs_;

        if (windowEnd > nowMs)
        {
            break;
        }

        result.push_back({
            windowStart,
            it->first.second,
            it->second
        });

        it = data_.erase(it);
    }

    flushedThroughMs_ =
        std::max(flushedThroughMs_, nowMs);

    return result;
}

std::uint64_t Aggregator::lateTrades() const
{
    return lateTrades_;
}