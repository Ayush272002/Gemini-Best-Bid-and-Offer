#pragma once

#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/websocket.hpp>
#include <string>
#include <string_view>

class WebSocketSession {
public:
    WebSocketSession(boost::asio::io_context& ioc,
                     boost::asio::ssl::context& ssl_ctx, std::string_view host,
                     std::string_view port, std::string_view target);

    ~WebSocketSession() noexcept;

    WebSocketSession(const WebSocketSession&) = delete;
    WebSocketSession& operator=(const WebSocketSession&) = delete;
    WebSocketSession(WebSocketSession&&) = delete;
    WebSocketSession& operator=(WebSocketSession&&) = delete;

    void write(std::string_view msg);
    std::size_t read(boost::beast::flat_buffer& buf,
                     boost::beast::error_code& ec);
    void cancel() noexcept;

private:
    using WsStream = boost::beast::websocket::stream<
        boost::beast::ssl_stream<boost::beast::tcp_stream>>;

    std::string host_;
    WsStream ws_;
};
