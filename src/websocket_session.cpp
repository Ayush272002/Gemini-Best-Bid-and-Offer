#include "websocket_session.hpp"

#include <openssl/err.h>

namespace beast = boost::beast;
namespace websocket = beast::websocket;
namespace http = beast::http;
namespace net = boost::asio;
namespace ssl = net::ssl;
using tcp = net::ip::tcp;

WebSocketSession::WebSocketSession(net::io_context& ioc, ssl::context& ssl_ctx,
                                   const std::string_view host,
                                   const std::string_view port,
                                   const std::string_view target)
    : host_(host), ws_(ioc, ssl_ctx) {
    const auto endpoints = tcp::resolver{ioc}.resolve(host_, std::string{port});
    beast::get_lowest_layer(ws_).connect(endpoints);

    if (!SSL_set_tlsext_host_name(ws_.next_layer().native_handle(),
                                  host_.c_str())) {
        beast::error_code ec{static_cast<int>(::ERR_get_error()),
                             net::error::get_ssl_category()};
        throw beast::system_error{ec};
    }

    ws_.next_layer().handshake(ssl::stream_base::client);

    ws_.set_option(
        websocket::stream_base::decorator([](websocket::request_type& req) {
            req.set(http::field::user_agent, "gemini-orderbook/1.0");
        }));
    ws_.handshake(host_, std::string{target});
}

WebSocketSession::~WebSocketSession() noexcept {
    try {
        if (ws_.is_open()) {
            beast::error_code ec;
            ws_.close(websocket::close_code::normal, ec);
        }
    } catch (...) {
    }
}

void WebSocketSession::write(std::string_view msg) {
    ws_.write(net::buffer(msg.data(), msg.size()));
}

std::size_t WebSocketSession::read(beast::flat_buffer& buf,
                                   beast::error_code& ec) {
    return ws_.read(buf, ec);
}

void WebSocketSession::cancel() noexcept {
    beast::get_lowest_layer(ws_).cancel();
}
