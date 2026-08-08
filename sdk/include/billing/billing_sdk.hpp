#pragma once

#include <memory>
#include <string>
#include <vector>

#include <boost/asio/awaitable.hpp>

namespace billing {

// T0: intentionally empty skeleton. Router (T3) populates a real Request from the incoming
// HTTP call once it exists; only the handler signature shape matters for plugin registration.
class Request {};

// T0: intentionally minimal skeleton — just enough for a handler to return something.
// Status/body/headers are added once the HTTP transport (T1) and UI contract (T4) exist.
class Response {
public:
    static Response Ok() { return Response{}; }

private:
    Response() = default;
};

enum class HttpMethod {
    kGet,
    kPost,
    kPut,
    kDelete,
    kPatch,
};

// T0 scope: path/method/scope only. UI fields (title/nav_section/input_schema/ui_hints) are
// added in T4 — see docs/core-implementation-plan.md, section 6.
struct EndpointDescriptor {
    std::string path;
    HttpMethod method = HttpMethod::kGet;
    std::string required_scope;
};

class EndpointHandler {
public:
    EndpointHandler() = default;
    EndpointHandler(const EndpointHandler&) = delete;
    EndpointHandler& operator=(const EndpointHandler&) = delete;
    EndpointHandler(EndpointHandler&&) = delete;
    EndpointHandler& operator=(EndpointHandler&&) = delete;
    virtual ~EndpointHandler() = default;
    virtual boost::asio::awaitable<Response> Handle(Request req) = 0;
};

// One endpoint registered by a plugin: descriptor plus the handler that serves it.
struct EndpointRegistration {
    EndpointDescriptor descriptor;
    std::unique_ptr<EndpointHandler> handler;
};

// Passed by reference to billing_plugin_register(). The plugin calls RegisterEndpoint() for
// each endpoint it exposes; the core reads the accumulated registrations back afterwards via
// ReleaseRegistrations().
class PluginRegistrar {
public:
    void RegisterEndpoint(EndpointDescriptor descriptor, std::unique_ptr<EndpointHandler> handler);

    // Core-side only: hands ownership of everything registered so far to the caller and leaves
    // the registrar empty. Not part of the surface a plugin author is expected to call.
    std::vector<EndpointRegistration> ReleaseRegistrations();

private:
    std::vector<EndpointRegistration> registrations_;
};

} // namespace billing
