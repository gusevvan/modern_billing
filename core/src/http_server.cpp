#include "billing/core/http_server.hpp"

#include <exception>

#include <boost/asio/as_tuple.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/ip/address.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>

namespace billing::core {

namespace {

namespace beast_http = boost::beast::http;

beast_http::response<beast_http::string_body>
BuildResponse(const beast_http::request<beast_http::string_body>& request) {
    beast_http::response<beast_http::string_body> response;
    response.version(request.version());
    response.keep_alive(false);
    response.set(beast_http::field::content_type, "text/plain");
    if (request.method() == beast_http::verb::get && request.target() == "/healthz") {
        response.result(beast_http::status::ok);
        response.body() = "ok";
    } else {
        response.result(beast_http::status::not_found);
        response.body() = "not found";
    }
    response.prepare_payload();
    return response;
}

} // namespace

HttpServer::HttpServer(boost::asio::io_context& io_context, std::string_view address,
                       unsigned short port, std::size_t thread_count)
    : io_context_(io_context),
      acceptor_(io_context, boost::asio::ip::tcp::endpoint(
                                boost::asio::ip::make_address(std::string(address)), port)),
      thread_count_(thread_count) {}

HttpServer::~HttpServer() {
    if (!stopped_) {
        Stop();
    }
}

unsigned short HttpServer::Port() const {
    return acceptor_.local_endpoint().port();
}

void HttpServer::Start() {
    boost::asio::co_spawn(io_context_, AcceptLoop(), boost::asio::detached);
    workers_.reserve(thread_count_);
    for (std::size_t i = 0; i < thread_count_; ++i) {
        workers_.emplace_back([this] { io_context_.run(); });
    }
}

void HttpServer::Stop() {
    if (stopped_) {
        return;
    }
    stopped_ = true;
    // Must only touch the acceptor from within the io_context — post(), not a direct call from
    // whichever thread calls Stop(). Closing it completes the accept loop's pending
    // async_accept with operation_aborted, which lets AcceptLoop() return instead of looping
    // again; once that and any short-lived in-flight HandleConnection() coroutines finish, each
    // worker's io_context_.run() returns on its own — no forced io_context_.stop(), no
    // abandoned coroutine frames left for ASan to flag. No strand around the acceptor: close()
    // cancelling a pending async_accept from a handler running on the same io_context is the
    // standard Asio shutdown idiom (Asio's reactor serializes cancellation against the pending
    // op internally) — there is only ever one outstanding async_accept, never concurrent
    // mutating calls on the acceptor from independent threads.
    boost::asio::post(io_context_, [this] {
        // Pre-BOOST_ASIO_NO_DEPRECATED close(ec) also returns a copy of ec for a transitional
        // call style we don't use — the out-param is what we want, the return is redundant
        // (clang-tidy's bugprone-unused-return-value still flags it; accepted noise).
        boost::system::error_code ec;
        acceptor_.close(ec);
    });
    workers_.clear(); // std::jthread's destructor joins.
}

boost::asio::awaitable<void> HttpServer::AcceptLoop() {
    while (true) {
        auto [ec, socket] =
            co_await acceptor_.async_accept(boost::asio::as_tuple(boost::asio::use_awaitable));
        if (ec) {
            // Acceptor closed via Stop(), or a fatal accept error — either way, stop accepting.
            co_return;
        }
        boost::asio::co_spawn(io_context_, HandleConnection(std::move(socket)),
                              boost::asio::detached);
    }
}

// static
boost::asio::awaitable<void> HttpServer::HandleConnection(boost::asio::ip::tcp::socket socket) {
    // co_spawn(..., detached) calls std::terminate() on an uncaught exception — a malformed
    // request or a peer resetting the connection mid-write must not take down the whole core
    // process.
    try {
        boost::beast::flat_buffer buffer;
        beast_http::request<beast_http::string_body> request;
        co_await beast_http::async_read(socket, buffer, request, boost::asio::use_awaitable);

        const auto response = BuildResponse(request);
        co_await beast_http::async_write(socket, response, boost::asio::use_awaitable);

        // Same redundant-return note as in Stop() above.
        boost::system::error_code ec;
        socket.shutdown(boost::asio::ip::tcp::socket::shutdown_send, ec);
    } catch (const std::exception&) {
    }
}

} // namespace billing::core
