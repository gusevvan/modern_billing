#pragma once

#include <cstddef>
#include <string_view>
#include <thread>
#include <vector>

#include <boost/asio/awaitable.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>

namespace billing::core {

// T1 scope only: a transport-layer TCP/HTTP listener with a single hardcoded test response
// (GET /healthz). It does not know about plugins, sessions, or routing — matching HttpServer's
// stated responsibility in docs/core-implementation-plan.md section 2 ("не знает про
// плагины/сессии — только парсит HTTP и передаёт в Router"). Router (T3) does not exist yet, so
// there is nowhere to hand requests off to; this class owns request handling directly until then.
//
// One request per connection, no keep-alive — there is no real client yet, so connection reuse
// buys nothing today.
class HttpServer {
public:
    // io_context is owned by the caller and must outlive this HttpServer — T1 never creates its
    // own io_context, specifically so T3's Router can later co_spawn plugin handlers onto the
    // same io_context as the listener (docs/core-implementation-plan.md section 5).
    HttpServer(boost::asio::io_context& io_context, std::string_view address, unsigned short port,
               std::size_t thread_count);
    ~HttpServer();

    HttpServer(const HttpServer&) = delete;
    HttpServer& operator=(const HttpServer&) = delete;
    // Not movable either: Start() launches worker threads whose lambdas capture `this` — moving
    // the object out from under them would leave those threads pointing at a stale address.
    HttpServer(HttpServer&&) = delete;
    HttpServer& operator=(HttpServer&&) = delete;

    // The bound port — resolves the actual OS-assigned port when constructed with port 0.
    // Valid immediately after construction; the acceptor is bound in the constructor, not Start().
    [[nodiscard]] unsigned short Port() const;

    // Non-blocking: spawns the accept loop and starts thread_count worker threads running
    // io_context.run(). Safe to additionally run io_context.run() on the caller's own thread.
    void Start();

    // Idempotent. Closes the acceptor and joins the worker threads once all in-flight
    // connections finish naturally (no forced io_context.stop(), no abandoned coroutines — see
    // http_server.cpp for why this matters under ASan/TSan).
    void Stop();

private:
    boost::asio::awaitable<void> AcceptLoop();
    static boost::asio::awaitable<void> HandleConnection(boost::asio::ip::tcp::socket socket);

    boost::asio::io_context& io_context_;
    boost::asio::ip::tcp::acceptor acceptor_;
    std::size_t thread_count_;
    std::vector<std::jthread> workers_;
    bool stopped_ = false;
};

} // namespace billing::core
