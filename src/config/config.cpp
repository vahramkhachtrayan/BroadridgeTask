#include "config/config.hpp"

#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>

Config loadConfig(const std::string& path)
{
    std::ifstream file(path);

    if (!file)
    {
        throw std::runtime_error("Cannot open config file: " + path);
    }

    nlohmann::json json;
    file >> json;

    Config config;

    config.symbols = json.at("symbols").get<std::vector<std::string>>();
    config.windowMs = json.at("window_ms").get<std::uint64_t>();
    config.flushIntervalMs = json.at("flush_interval_ms").get<std::uint64_t>();
    config.outputFile = json.at("output_file").get<std::string>();

    return config;
}