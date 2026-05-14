#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "gemini_connector.hpp"
#include "orderbook.hpp"

using json = nlohmann::json;

static json make_l2(std::initializer_list<std::array<std::string, 3>> changes) {
    json arr = json::array();
    for (const auto& c : changes)
        arr.push_back(json::array({c[0], c[1], c[2]}));
    return {{"type", "l2_updates"},
            {"symbol", "BTCUSD"},
            {"changes", arr},
            {"trades", json::array()}};
}

TEST(OrderBookTest, EmptyBookReturnsNullopt) {
    OrderBook book;
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, SingleBid) {
    OrderBook book;
    book.apply("buy", "50000.00", "1.5");

    const auto bid = book.best_bid();
    ASSERT_TRUE(bid.has_value());
    EXPECT_DOUBLE_EQ(bid->price, 50000.0);
    EXPECT_DOUBLE_EQ(bid->qty, 1.5);
    EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBookTest, SingleAsk) {
    OrderBook book;
    book.apply("sell", "50001.00", "2.0");

    const auto ask = book.best_ask();
    ASSERT_TRUE(ask.has_value());
    EXPECT_DOUBLE_EQ(ask->price, 50001.0);
    EXPECT_DOUBLE_EQ(ask->qty, 2.0);
    EXPECT_FALSE(book.best_bid().has_value());
}

TEST(OrderBookTest, BestBidIsHighestPrice) {
    OrderBook book;
    book.apply("buy", "49999.00", "1.0");
    book.apply("buy", "50000.00", "2.0");
    book.apply("buy", "49500.00", "3.0");

    const auto bid = book.best_bid();
    ASSERT_TRUE(bid.has_value());
    EXPECT_DOUBLE_EQ(bid->price, 50000.0);
    EXPECT_DOUBLE_EQ(bid->qty, 2.0);
    EXPECT_EQ(book.bid_levels(), 3u);
}

TEST(OrderBookTest, BestAskIsLowestPrice) {
    OrderBook book;
    book.apply("sell", "50002.00", "1.0");
    book.apply("sell", "50001.00", "2.0");
    book.apply("sell", "50003.00", "0.5");

    const auto ask = book.best_ask();
    ASSERT_TRUE(ask.has_value());
    EXPECT_DOUBLE_EQ(ask->price, 50001.0);
    EXPECT_DOUBLE_EQ(ask->qty, 2.0);
    EXPECT_EQ(book.ask_levels(), 3u);
}

TEST(OrderBookTest, RemoveLevelWithZeroQty) {
    OrderBook book;
    book.apply("buy", "50000.00", "1.0");
    book.apply("sell", "50001.00", "1.0");

    book.apply("buy", "50000.00", "0");
    book.apply("sell", "50001.00", "0");

    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value());
    EXPECT_EQ(book.bid_levels(), 0u);
    EXPECT_EQ(book.ask_levels(), 0u);
}

TEST(OrderBookTest, UpdateExistingLevel) {
    OrderBook book;
    book.apply("buy", "50000.00", "1.0");
    book.apply("buy", "50000.00", "3.5");

    const auto bid = book.best_bid();
    ASSERT_TRUE(bid.has_value());
    EXPECT_DOUBLE_EQ(bid->qty, 3.5);
    EXPECT_EQ(book.bid_levels(), 1u);
}

TEST(OrderBookTest, RemovingBestBidExposesNextLevel) {
    OrderBook book;
    book.apply("buy", "50000.00", "1.0");
    book.apply("buy", "49999.00", "2.0");

    book.apply("buy", "50000.00", "0");

    const auto bid = book.best_bid();
    ASSERT_TRUE(bid.has_value());
    EXPECT_DOUBLE_EQ(bid->price, 49999.0);
    EXPECT_DOUBLE_EQ(bid->qty, 2.0);
    EXPECT_EQ(book.bid_levels(), 1u);
}

TEST(OrderBookTest, RemovingBestAskExposesNextLevel) {
    OrderBook book;
    book.apply("sell", "50001.00", "1.0");
    book.apply("sell", "50002.00", "2.0");

    book.apply("sell", "50001.00", "0");

    const auto ask = book.best_ask();
    ASSERT_TRUE(ask.has_value());
    EXPECT_DOUBLE_EQ(ask->price, 50002.0);
    EXPECT_DOUBLE_EQ(ask->qty, 2.0);
    EXPECT_EQ(book.ask_levels(), 1u);
}

TEST(OrderBookTest, ClearEmptiesBothSides) {
    OrderBook book;
    book.apply("buy", "50000.00", "1.0");
    book.apply("sell", "50001.00", "1.0");
    book.clear();

    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value());
    EXPECT_EQ(book.bid_levels(), 0u);
    EXPECT_EQ(book.ask_levels(), 0u);
}

TEST(OrderBookTest, RemoveNonExistentLevelIsNoOp) {
    OrderBook book;
    book.apply("buy", "50000.00", "1.0");
    book.apply("buy", "99999.99", "0");

    EXPECT_EQ(book.bid_levels(), 1u);
    ASSERT_TRUE(book.best_bid().has_value());
    EXPECT_DOUBLE_EQ(book.best_bid()->price, 50000.0);
}

TEST(OrderBookTest, PriceWithEightDecimalPlaces) {
    OrderBook book;
    book.apply("buy", "50000.12345678", "0.00000001");
    book.apply("sell", "50001.87654321", "0.00000001");

    EXPECT_NEAR(book.best_bid()->price, 50000.12345678, 1e-6);
    EXPECT_NEAR(book.best_ask()->price, 50001.87654321, 1e-6);
}

TEST(OrderBookTest, ManySidedLevels) {
    OrderBook book;
    for (int i = 5; i >= 1; --i)
        book.apply("buy", std::to_string(50000.0 - i), "1.0");
    for (int i = 1; i <= 5; ++i)
        book.apply("sell", std::to_string(50001.0 + i), "1.0");

    EXPECT_EQ(book.bid_levels(), 5u);
    EXPECT_EQ(book.ask_levels(), 5u);
    EXPECT_LT(book.best_ask()->price, book.best_bid()->price + 10.0);
}

TEST(ProcessL2MessageTest, IgnoresHeartbeat) {
    OrderBook book;
    const json msg = {{"type", "heartbeat"}, {"timestamp", 12345}};
    process_l2_message(msg, book);

    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value());
}

TEST(ProcessL2MessageTest, IgnoresSubscriptionAck) {
    OrderBook book;
    const json msg = {{"type", "subscription_ack"},
                      {"subscriptions", json::array()}};
    process_l2_message(msg, book);

    EXPECT_EQ(book.bid_levels(), 0u);
}

TEST(ProcessL2MessageTest, IgnoresMissingTypeField) {
    OrderBook book;
    const json msg = {{"something_else", "l2_updates"}};
    process_l2_message(msg, book);

    EXPECT_FALSE(book.best_bid().has_value());
}

TEST(ProcessL2MessageTest, AppliesBuyChange) {
    OrderBook book;
    process_l2_message(make_l2({{"buy", "50000.00", "1.5"}}), book);

    ASSERT_TRUE(book.best_bid().has_value());
    EXPECT_DOUBLE_EQ(book.best_bid()->price, 50000.0);
    EXPECT_DOUBLE_EQ(book.best_bid()->qty, 1.5);
}

TEST(ProcessL2MessageTest, AppliesSellChange) {
    OrderBook book;
    process_l2_message(make_l2({{"sell", "50001.00", "2.0"}}), book);

    ASSERT_TRUE(book.best_ask().has_value());
    EXPECT_DOUBLE_EQ(book.best_ask()->price, 50001.0);
    EXPECT_DOUBLE_EQ(book.best_ask()->qty, 2.0);
}

TEST(ProcessL2MessageTest, ZeroQtyRemovesLevel) {
    OrderBook book;
    book.apply("buy", "50000.00", "1.0");

    process_l2_message(make_l2({{"buy", "50000.00", "0"}}), book);

    EXPECT_FALSE(book.best_bid().has_value());
}

TEST(ProcessL2MessageTest, MultipleChangesInOneMessage) {
    OrderBook book;
    process_l2_message(make_l2({{"buy", "49999.00", "1.0"},
                                {"buy", "50000.00", "2.5"},
                                {"sell", "50001.00", "3.0"},
                                {"sell", "50002.00", "0.5"}}),
                       book);

    ASSERT_TRUE(book.best_bid().has_value());
    ASSERT_TRUE(book.best_ask().has_value());
    EXPECT_DOUBLE_EQ(book.best_bid()->price, 50000.0);
    EXPECT_DOUBLE_EQ(book.best_ask()->price, 50001.0);
    EXPECT_EQ(book.bid_levels(), 2u);
    EXPECT_EQ(book.ask_levels(), 2u);
}

TEST(ProcessL2MessageTest, MalformedChangeTripletIsSkipped) {
    OrderBook book;

    json changes = json::array();
    changes.push_back(json::array({"buy", "50000.00"}));
    changes.push_back(json::array({"sell", "50001.00", "1.0"}));

    const json msg = {{"type", "l2_updates"},
                      {"symbol", "BTCUSD"},
                      {"changes", changes},
                      {"trades", json::array()}};
    process_l2_message(msg, book);

    EXPECT_FALSE(book.best_bid().has_value());
    ASSERT_TRUE(book.best_ask().has_value());
    EXPECT_DOUBLE_EQ(book.best_ask()->price, 50001.0);
}

TEST(ProcessL2MessageTest, MissingChangesFieldIsNoOp) {
    OrderBook book;
    const json msg = {{"type", "l2_updates"}, {"symbol", "BTCUSD"}};
    process_l2_message(msg, book);

    EXPECT_EQ(book.bid_levels(), 0u);
    EXPECT_EQ(book.ask_levels(), 0u);
}

TEST(ProcessL2MessageTest, SnapshotThenIncrementalUpdate) {
    OrderBook book;

    process_l2_message(make_l2({{"buy", "49998.00", "0.1"},
                                {"buy", "49999.00", "0.5"},
                                {"buy", "50000.00", "1.0"},
                                {"sell", "50001.00", "2.0"},
                                {"sell", "50002.00", "1.5"},
                                {"sell", "50003.00", "0.8"}}),
                       book);

    EXPECT_DOUBLE_EQ(book.best_bid()->price, 50000.0);
    EXPECT_DOUBLE_EQ(book.best_ask()->price, 50001.0);

    process_l2_message(make_l2({{"buy", "50000.00", "0"},
                                {"buy", "50000.50", "0.75"},
                                {"sell", "50001.00", "0.5"}}),
                       book);

    EXPECT_DOUBLE_EQ(book.best_bid()->price, 50000.50);
    EXPECT_DOUBLE_EQ(book.best_bid()->qty, 0.75);
    EXPECT_DOUBLE_EQ(book.best_ask()->price, 50001.0);
    EXPECT_DOUBLE_EQ(book.best_ask()->qty, 0.5);
    EXPECT_EQ(book.bid_levels(), 3u);
    EXPECT_EQ(book.ask_levels(), 3u);
}
