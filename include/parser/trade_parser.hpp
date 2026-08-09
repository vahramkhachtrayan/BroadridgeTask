#pragma once

#include "model/trade.hpp"

#include <optional>
#include <string>

std::optional<Trade> parseTrade(const std::string& message);