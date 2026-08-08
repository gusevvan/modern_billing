#include <memory>
#include <string>

#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>

#include <gtest/gtest.h>

#include "billing/core/http_server.hpp"

namespace {

namespace beast_http = boost::beast::http;

class HttpServerTest : public ::testing::Test {
protected:
    void SetUp() override {
        server_ = std::make_unique<billing::core::HttpServer>(io_context_, "127.0.0.1", 0, 2);
        server_->Start();
    }

    // Runs even if an ASSERT_* inside a test body fails partway through — no leaked server
    // threads survive into the next test.
    void TearDown() override { server_->Stop(); }

    beast_http::response<beast_http::string_body> Get(const std::string& target) {
        return Send(beast_http::verb::get, target);
    }

    beast_http::response<beast_http::string_body> Send(beast_http::verb method,
                                                       const std::string& target) {
        boost::asio::io_context client_io_context;
        boost::asio::ip::tcp::socket socket(client_io_context);
        const boost::asio::ip::tcp::endpoint endpoint(boost::asio::ip::make_address("127.0.0.1"),
                                                      server_->Port());
        socket.connect(endpoint);

        beast_http::request<beast_http::empty_body> request{method, target, 11};
        request.set(beast_http::field::host, "127.0.0.1");
        beast_http::write(socket, request);

        boost::beast::flat_buffer buffer;
        beast_http::response<beast_http::string_body> response;
        beast_http::read(socket, buffer, response);
        return response;
    }

    boost::asio::io_context io_context_;
    std::unique_ptr<billing::core::HttpServer> server_;
};

} // namespace

TEST_F(HttpServerTest, HealthzReturnsOk) {
    const auto response = Get("/healthz");
    EXPECT_EQ(response.result(), beast_http::status::ok);
    EXPECT_EQ(response.body(), "ok");
}

TEST_F(HttpServerTest, UnknownPathReturnsNotFound) {
    const auto response = Get("/nope");
    EXPECT_EQ(response.result(), beast_http::status::not_found);
}

TEST_F(HttpServerTest, NonGetMethodOnHealthzReturnsNotFound) {
    const auto response = Send(beast_http::verb::post, "/healthz");
    EXPECT_EQ(response.result(), beast_http::status::not_found);
}
