#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <chrono>
#include <csignal>
#include <optional>
#include <thread>

#include "gemini_connector.hpp"

static volatile sig_atomic_t g_interrupted = 0;

extern "C" void on_signal(int) noexcept { g_interrupted = 1; }

int main() {
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);

    const auto bbo_log = spdlog::stdout_color_mt("bbo");
    bbo_log->set_pattern("%v");

    std::optional<PriceLevel> prev_bid, prev_ask;

    GeminiConnector connector{
        [&prev_bid, &prev_ask, &bbo_log](const OrderBook& book) {
            const auto bid = book.best_bid();
            const auto ask = book.best_ask();
            if (!bid || !ask) return;

            const bool changed =
                !prev_bid || !prev_ask || bid->price != prev_bid->price ||
                bid->qty != prev_bid->qty || ask->price != prev_ask->price ||
                ask->qty != prev_ask->qty;

            if (!changed) return;

            bbo_log->info("{:.2f} {:.8f} - {:.2f} {:.8f}", bid->price, bid->qty,
                          ask->price, ask->qty);

            prev_bid = bid;
            prev_ask = ask;
        }};

    std::jthread worker{[&connector](const std::stop_token& st) {
        try {
            connector.run(st);
        } catch (const std::exception& e) {
            spdlog::error("Fatal: {}", e.what());
        }
    }};

    while (!g_interrupted)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

    worker.request_stop();
    return 0;
}
