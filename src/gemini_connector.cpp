#include "gemini_connector.hpp"

#include <spdlog/spdlog.h>

#include <nlohmann/json.hpp>
#include <stop_token>
#include <string>

#include "websocket_session.hpp"

namespace net = boost::asio;
namespace ssl = boost::asio::ssl;
using json = nlohmann::json;

void process_l2_message(const json& msg, OrderBook& book) {
    const auto type_it = msg.find("type");
    if (type_it == msg.end() || !type_it->is_string()) return;
    if (type_it->get<std::string>() != "l2_updates") return;

    const auto changes_it = msg.find("changes");
    if (changes_it == msg.end() || !changes_it->is_array()) return;

    for (const auto& change : *changes_it) {
        if (!change.is_array() || change.size() < 3) [[unlikely]]
            continue;
        if (!change[0].is_string() || !change[1].is_string() ||
            !change[2].is_string()) [[unlikely]]
            continue;

        book.apply(change[0].get<std::string>(), change[1].get<std::string>(),
                   change[2].get<std::string>());
    }
}

GeminiConnector::GeminiConnector(UpdateCallback on_update)
    : on_update_(std::move(on_update)), ssl_ctx_(ssl::context::tlsv12_client) {
#ifdef __APPLE__
    ssl_ctx_.load_verify_file("/etc/ssl/cert.pem");
#else
    ssl_ctx_.set_default_verify_paths();
#endif
    ssl_ctx_.set_verify_mode(ssl::verify_peer);
}

void GeminiConnector::run(const std::stop_token& st) {
    WebSocketSession session{ioc_, ssl_ctx_, kHost, kPort, kTarget};

    const json subscribe = {
        {"type", "subscribe"},
        {"subscriptions", {{{"name", "l2"}, {"symbols", {"BTCUSD"}}}}}};
    session.write(subscribe.dump());

    spdlog::info("Connected to Gemini L2 feed. Waiting for data…");

    const std::stop_callback cancel_on_stop{
        st, [&session]() noexcept { session.cancel(); }};

    boost::beast::flat_buffer buf;
    while (!st.stop_requested()) {
        boost::beast::error_code ec;
        buf.clear();
        session.read(buf, ec);

        if (ec == boost::beast::websocket::error::closed ||
            ec == net::error::operation_aborted)
            break;

        if (ec) [[unlikely]] {
            spdlog::error("Read error: {}", ec.message());
            break;
        }

        try {
            const json msg =
                json::parse(boost::beast::buffers_to_string(buf.data()));
            process_l2_message(msg, book_);
            on_update_(book_);
        } catch (const json::exception& e) {
            spdlog::warn("JSON parse error: {}", e.what());
        }
    }
}
