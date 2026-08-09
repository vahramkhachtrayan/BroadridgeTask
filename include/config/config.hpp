#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct Config
{
    std::vector<std::string> symbols;
    std::uint64_t windowMs;
    std::uint64_t flushIntervalMs;
    std::string outputFile;
};

Config loadConfig(const std::string& path);