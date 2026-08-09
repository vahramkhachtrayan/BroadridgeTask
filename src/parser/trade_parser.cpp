#include "parser/trade_parser.hpp"

#include <iostream>
#include <nlohmann/json.hpp>

std::optional<Trade> parseTrade(const std::string& message)
{
    try
    {
        auto json = nlohmann::json::parse(message);

        // Combined Binance stream:
        // { "stream": "...", "data": { trade event } }
        if (json.contains("data"))
        {
            json = json.at("data");
        }

        Trade trade;

        trade.symbol = json.at("s").get<std::string>();
        trade.price = std::stold(json.at("p").get<std::string>());
        trade.quantity = std::stold(json.at("q").get<std::string>());
        trade.timestamp = json.at("T").get<std::uint64_t>();

        return trade;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Invalid trade message: "
                  << e.what() << '\n';

        return std::nullopt;
    }
}