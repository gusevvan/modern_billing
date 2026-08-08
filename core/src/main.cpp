#include <algorithm>
#include <cstddef>
#include <string_view>
#include <thread>

#include <boost/asio/io_context.hpp>

#include "billing/core/http_server.hpp"

int main() {
    constexpr unsigned short kPort = 8080;
    constexpr std::string_view kAddress = "127.0.0.1";

    boost::asio::io_context io_context;
    const std::size_t thread_count = std::max<std::size_t>(2, std::thread::hardware_concurrency());
    billing::core::HttpServer server(io_context, kAddress, kPort, thread_count);
    server.Start();
    io_context.run();
}
