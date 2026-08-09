#include "parser/trade_parser.hpp"

#include <gtest/gtest.h>

TEST(TradeParserTest, ParsesBinanceTrade)
{
    const std::string message = R"(
    {
        "e": "trade",
        "E": 1768227800123,
        "s": "BTCUSDT",
        "t": 12345,
        "p": "43012.10000000",
        "q": "0.00512000",
        "T": 1768227800123,
        "m": false,
        "M": true
    }
    )";

    auto trade = parseTrade(message);

    ASSERT_TRUE(trade.has_value());

    EXPECT_EQ(trade->symbol, "BTCUSDT");
    EXPECT_DOUBLE_EQ(
        static_cast<double>(trade->price),
        43012.1);

    EXPECT_DOUBLE_EQ(
        static_cast<double>(trade->quantity),
        0.00512);

    EXPECT_EQ(
        trade->timestamp,
        1768227800123ULL);
}

TEST(TradeParserTest, ParsesCombinedStreamTrade)
{
    const std::string message = R"(
    {
        "stream": "btcusdt@trade",
        "data": {
            "e": "trade",
            "E": 1768227800123,
            "s": "BTCUSDT",
            "t": 12345,
            "p": "43012.10000000",
            "q": "0.00512000",
            "T": 1768227800123,
            "m": false,
            "M": true
        }
    }
    )";

    auto trade = parseTrade(message);

    ASSERT_TRUE(trade.has_value());

    EXPECT_EQ(trade->symbol, "BTCUSDT");
    EXPECT_EQ(
        trade->timestamp,
        1768227800123ULL);
}

TEST(TradeParserTest, RejectsMalformedJson)
{
    const std::string message =
        R"({"s":"BTCUSDT","p":broken})";

    auto trade = parseTrade(message);

    EXPECT_FALSE(trade.has_value());
}

TEST(TradeParserTest, RejectsMissingFields)
{
    const std::string message = R"(
    {
        "s": "BTCUSDT",
        "p": "43012.10000000"
    }
    )";

    auto trade = parseTrade(message);

    EXPECT_FALSE(trade.has_value());
}