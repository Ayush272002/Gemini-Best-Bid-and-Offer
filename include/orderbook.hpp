#pragma once

#include <functional>
#include <map>
#include <optional>
#include <string_view>

struct PriceLevel {
    double price{};
    double qty{};
};

class OrderBook {
public:
    void apply(std::string_view side, std::string_view price_str,
               std::string_view qty_str);
    void clear() noexcept;

    [[nodiscard]] std::optional<PriceLevel> best_bid() const noexcept;
    [[nodiscard]] std::optional<PriceLevel> best_ask() const noexcept;
    [[nodiscard]] std::size_t bid_levels() const noexcept {
        return bids_.size();
    }
    [[nodiscard]] std::size_t ask_levels() const noexcept {
        return asks_.size();
    }

private:
    [[nodiscard]] static int64_t to_key(std::string_view price_str);
    [[nodiscard]] static double key_to_price(int64_t key) noexcept;
    [[nodiscard]] static double parse_qty(std::string_view qty_str);

    std::map<int64_t, double, std::greater<>> bids_;
    std::map<int64_t, double> asks_;
};
