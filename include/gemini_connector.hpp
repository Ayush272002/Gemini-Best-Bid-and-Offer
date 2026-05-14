#pragma once

#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <functional>
#include <nlohmann/json.hpp>
#include <stop_token>
#include <string_view>

#include "orderbook.hpp"

void process_l2_message(const nlohmann::json& msg, OrderBook& book);

class GeminiConnector {
public:
    using UpdateCallback = std::function<void(const OrderBook&)>;

    explicit GeminiConnector(UpdateCallback on_update);

    void run(const std::stop_token& st);

    [[nodiscard]] const OrderBook& order_book() const noexcept { return book_; }

private:
    static constexpr std::string_view kHost = "api.gemini.com";
    static constexpr std::string_view kPort = "443";
    static constexpr std::string_view kTarget = "/v2/marketdata";

    UpdateCallback on_update_;
    OrderBook book_;

    boost::asio::io_context ioc_;
    boost::asio::ssl::context ssl_ctx_;
};
