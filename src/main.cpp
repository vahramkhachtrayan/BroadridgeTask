#include "aggregation/aggregator.hpp"
#include "config/config.hpp"
#include "output/output_writer.hpp"
#include "parser/trade_parser.hpp"

#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/signal_set.hpp>
#include <boost/asio/ssl/context.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/websocket.hpp>

#include <chrono>
#include <csignal>
#include <cstdint>
#include <iostream>
#include <string>

namespace asio = boost::asio;
namespace beast = boost::beast;
namespace websocket = beast::websocket;
namespace ssl = asio::ssl;

using tcp = asio::ip::tcp;

namespace
{

std::uint64_t currentTimeMs()
{
    const auto now =
        std::chrono::system_clock::now().time_since_epoch();

    return std::chrono::duration_cast<std::chrono::milliseconds>(
               now)
        .count();
}

std::string buildTarget(const Config& config)
{
    std::string target = "/stream?streams=";

    for (std::size_t i = 0; i < config.symbols.size(); ++i)
    {
        if (i != 0)
        {
            target += "/";
        }

        target += config.symbols[i] + "@trade";
    }

    return target;
}

}

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr
            << "Usage: "
            << argv[0]
            << " <config.json>\n";

        return 1;
    }

    try
    {
        const Config config = loadConfig(argv[1]);

        Aggregator aggregator(config.windowMs);
        OutputWriter writer(config.outputFile);

        const std::string host = "stream.binance.com";
        const std::string port = "9443";
        const std::string target = buildTarget(config);

        asio::io_context io;

        ssl::context sslContext{
            ssl::context::tls_client
        };

        sslContext.set_default_verify_paths();

        tcp::resolver resolver{io};

        websocket::stream<
            beast::ssl_stream<beast::tcp_stream>>
            ws{io, sslContext};

        const auto endpoints =
            resolver.resolve(host, port);

        beast::get_lowest_layer(ws).connect(endpoints);

        ws.next_layer().handshake(
            ssl::stream_base::client);

        ws.handshake(host, target);

        std::cout
            << "Connected to Binance\n"
            << "Listening for "
            << config.symbols.size()
            << " symbols\n";

        beast::flat_buffer buffer;

        asio::steady_timer flushTimer{io};

        asio::signal_set signals{
            io,
            SIGINT,
            SIGTERM
        };

        bool stopping = false;

        std::function<void()> startRead;

        startRead = [&]()
        {
            ws.async_read(
                buffer,
                [&](boost::system::error_code error,
                    std::size_t)
                {
                    if (error)
                    {
                        if (!stopping &&
                            error != websocket::error::closed)
                        {
                            std::cerr
                                << "WebSocket read error: "
                                << error.message()
                                << '\n';
                        }

                        return;
                    }

                    const std::string message =
                        beast::buffers_to_string(
                            buffer.data());

                    buffer.consume(buffer.size());

                    auto trade = parseTrade(message);

                    if (trade)
                    {
                        aggregator.addTrade(*trade);
                    }

                    if (!stopping)
                    {
                        startRead();
                    }
                });
        };

        std::function<void()> scheduleFlush;

        scheduleFlush = [&]()
        {
            flushTimer.expires_after(
                std::chrono::milliseconds(
                    config.flushIntervalMs));

            flushTimer.async_wait(
                [&](boost::system::error_code error)
                {
                    if (error || stopping)
                    {
                        return;
                    }

                    auto closed =
                        aggregator.takeClosedWindows(
                            currentTimeMs());

                    writer.write(closed);

                    scheduleFlush();
                });
        };

        signals.async_wait(
            [&](boost::system::error_code error, int)
            {
                if (error || stopping)
                {
                    return;
                }

                stopping = true;

                std::cout << "Stopping...\n";

                boost::system::error_code timerError;
                flushTimer.cancel(timerError);

                auto closed =
                    aggregator.takeClosedWindows(
                        currentTimeMs());

                writer.write(closed);

                std::cout
                    << "Late trades dropped: "
                    << aggregator.lateTrades()
                    << '\n';

                ws.async_close(
                    websocket::close_code::normal,
                    [&](boost::system::error_code closeError)
                    {
                        if (closeError &&
                            closeError !=
                                asio::ssl::error::stream_truncated)
                        {
                            std::cerr
                                << "WebSocket close error: "
                                << closeError.message()
                                << '\n';
                        }

                        io.stop();
                    });
            });

        startRead();
        scheduleFlush();

        io.run();

        std::cout << "Stopped\n";
    }
    catch (const std::exception& e)
    {
        std::cerr
            << "Error: "
            << e.what()
            << '\n';

        return 1;
    }

    return 0;
}