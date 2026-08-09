#include "output/output_writer.hpp"

#include <cstdint>
#include <ctime>
#include <iomanip>
#include <stdexcept>
#include <string>

namespace
{

std::string formatTimestamp(std::uint64_t timestampMs)
{
    const std::time_t seconds =
        static_cast<std::time_t>(timestampMs / 1000);

    std::tm timeInfo{};

    gmtime_r(&seconds, &timeInfo);

    char buffer[32];

    std::strftime(
        buffer,
        sizeof(buffer),
        "%Y-%m-%dT%H:%M:%SZ",
        &timeInfo
    );

    return buffer;
}

}

OutputWriter::OutputWriter(const std::string& path)
    : file_(path, std::ios::app)
{
    if (!file_)
    {
        throw std::runtime_error(
            "Cannot open output file: " + path
        );
    }
}

void OutputWriter::write(
    const std::vector<WindowResult>& windows)
{
    std::uint64_t currentWindow = 0;
    bool firstWindow = true;

    for (const auto& item : windows)
    {
        if (firstWindow ||
            item.windowStart != currentWindow)
        {
            currentWindow = item.windowStart;
            firstWindow = false;

            file_
                << "timestamp="
                << formatTimestamp(currentWindow)
                << '\n';
        }

        file_
            << "symbol=" << item.symbol
            << " trades=" << item.stats.trades
            << " volume="
            << std::fixed
            << std::setprecision(8)
            << item.stats.volume
            << " min=" << item.stats.minPrice
            << " max=" << item.stats.maxPrice
            << '\n';
    }

    file_.flush();
}