#include "aggregation/aggregator.hpp"

#include <gtest/gtest.h>

TEST(AggregatorTest, TradeOnWindowBoundaryGoesToNextWindow)
{
    Aggregator aggregator(10000);

    Trade trade;
    trade.symbol = "BTCUSDT";
    trade.price = 100.0;
    trade.quantity = 2.0;
    trade.timestamp = 20000;

    aggregator.addTrade(trade);

    // Window [20000, 30000) is not closed yet.
    auto beforeClose = aggregator.takeClosedWindows(29999);

    EXPECT_TRUE(beforeClose.empty());

    // At exactly 30000 the window is closed.
    auto afterClose = aggregator.takeClosedWindows(30000);

    ASSERT_EQ(afterClose.size(), 1);

    EXPECT_EQ(afterClose[0].windowStart, 20000);
    EXPECT_EQ(afterClose[0].symbol, "BTCUSDT");
    EXPECT_EQ(afterClose[0].stats.trades, 1);
}

TEST(AggregatorTest, CalculatesStatistics)
{
    Aggregator aggregator(10000);

    Trade trade1{
        "BTCUSDT",
        100.0,
        2.0,
        1000
    };

    Trade trade2{
        "BTCUSDT",
        110.0,
        1.0,
        2000
    };

    Trade trade3{
        "BTCUSDT",
        90.0,
        3.0,
        3000
    };

    aggregator.addTrade(trade1);
    aggregator.addTrade(trade2);
    aggregator.addTrade(trade3);

    auto windows =
        aggregator.takeClosedWindows(10000);

    ASSERT_EQ(windows.size(), 1);

    const Stats& stats = windows[0].stats;

    EXPECT_EQ(stats.trades, 3);
    EXPECT_DOUBLE_EQ(
        static_cast<double>(stats.minPrice),
        90.0);

    EXPECT_DOUBLE_EQ(
        static_cast<double>(stats.maxPrice),
        110.0);

    // 100*2 + 110*1 + 90*3 = 580
    EXPECT_DOUBLE_EQ(
        static_cast<double>(stats.volume),
        580.0);
}

TEST(AggregatorTest, WindowWithNoTradesProducesNoResult)
{
    Aggregator aggregator(10000);

    auto windows =
        aggregator.takeClosedWindows(10000);

    EXPECT_TRUE(windows.empty());
}

TEST(AggregatorTest, DropsTradeForAlreadyFlushedWindow)
{
    Aggregator aggregator(10000);

    Trade firstTrade{
        "BTCUSDT",
        100.0,
        1.0,
        1000
    };

    aggregator.addTrade(firstTrade);

    // Flush the [0, 10000) window.
    auto windows =
        aggregator.takeClosedWindows(10000);

    ASSERT_EQ(windows.size(), 1);

    Trade lateTrade{
        "BTCUSDT",
        101.0,
        1.0,
        5000
    };

    aggregator.addTrade(lateTrade);

    EXPECT_EQ(aggregator.lateTrades(), 1);
}
