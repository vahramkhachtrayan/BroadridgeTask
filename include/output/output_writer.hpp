#pragma once

#include "aggregation/aggregator.hpp"

#include <fstream>
#include <string>
#include <vector>

class OutputWriter
{
public:
    explicit OutputWriter(const std::string& path);

    void write(const std::vector<WindowResult>& windows);

private:
    std::ofstream file_;
};