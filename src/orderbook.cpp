#include "orderbook.hpp"

#include <charconv>
#include <cmath>
#include <format>
#include <stdexcept>
#include <system_error>

static constexpr int64_t kPriceScale = 100'000'000LL;

static double parse_double(std::string_view sv) {
    double result{};
    const auto [ptr, ec] =
        std::from_chars(sv.data(), sv.data() + sv.size(), result);
    if (ec != std::errc{}) [[unlikely]]
        throw std::invalid_argument{
            std::format("Cannot parse '{}' as double", sv)};
    return result;
}

int64_t OrderBook::to_key(std::string_view price_str) {
    return static_cast<int64_t>(
        std::llround(parse_double(price_str) * kPriceScale));
}

double OrderBook::key_to_price(int64_t key) noexcept {
    return static_cast<double>(key) / static_cast<double>(kPriceScale);
}

double OrderBook::parse_qty(std::string_view qty_str) {
    return parse_double(qty_str);
}

void OrderBook::apply(const std::string_view side,
                      const std::string_view price_str,
                      const std::string_view qty_str) {
    const int64_t key = to_key(price_str);
    const double qty = parse_qty(qty_str);
    const bool is_bid = (side == "buy");

    if (qty == 0.0) {
        if (is_bid)
            bids_.erase(key);
        else
            asks_.erase(key);
    } else {
        if (is_bid)
            bids_[key] = qty;
        else
            asks_[key] = qty;
    }
}

void OrderBook::clear() noexcept {
    bids_.clear();
    asks_.clear();
}

std::optional<PriceLevel> OrderBook::best_bid() const noexcept {
    if (bids_.empty()) return std::nullopt;
    const auto& [key, qty] = *bids_.begin();
    return PriceLevel{key_to_price(key), qty};
}

std::optional<PriceLevel> OrderBook::best_ask() const noexcept {
    if (asks_.empty()) return std::nullopt;
    const auto& [key, qty] = *asks_.begin();
    return PriceLevel{key_to_price(key), qty};
}
