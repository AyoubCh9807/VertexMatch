#include <cstdint>
#include <drogon/drogon.h>
#include <iostream>
#include <list>
#include <map>
#include <spdlog/spdlog-inl.h>
#include <unordered_map>

// 1. The data representing a single L3 order
struct Order {
  uint64_t order_id;
  uint64_t sender_id;
  bool is_buy;
  uint32_t price;
  uint32_t quantity;

  // Order(order_id, sender_id, is_buy, price, quantity)
  Order(uint64_t order_id_, uint64_t sender_id_, bool is_buy_, uint32_t price_,
        uint32_t quantity_)
      : order_id(order_id_), sender_id(sender_id_), is_buy(is_buy_),
        price(price_), quantity(quantity_) {};
};

struct User {
  uint64_t user_id;
  uint32_t balance;
  uint32_t shares;
};

// 2. The Engine Class
class SimpleOrderBook {
private:
  // To lookup any order instantly by its ID when a cancel request comes in
  std::unordered_map<uint64_t, Order> order_registry;
  // I skipped this because i wanna start simple
  // std::unordered_map<uint64_t, std::list<Order>::iterator>
  //      order_location_registry;
  std::unordered_map<uint64_t, User> user_registry;

  // The actual "Book". Sorted from highest to lowest for Buys, lowest to
  // highest for Sells. Each price level maps to a list of orders (FIFO queue)
  std::map<uint32_t, std::list<Order>, std::greater<uint32_t>> buy_side;
  std::map<uint32_t, std::list<Order>, std::less<uint32_t>> sell_side;

public:
  // Suppose this function's execution will be wrapped in a try catch block
  void add_order(uint64_t user_id, uint64_t order_id, bool is_buy,
                 uint32_t price, uint32_t quantity) {
    // Logic goes here
    if (quantity <= 0) {
      spdlog::warn(
          "User with ID {} made a request containing an invalid quantity! ({})",
          user_id, quantity);
      return;
    };
    if (is_buy) {

      uint8_t is_trade =
          !sell_side.empty() && price >= sell_side.begin()->first;
      if (is_trade) {
        Order &resting_order = sell_side.begin()->second.front();
        int match_quantity = std::min(quantity, resting_order.quantity);
        double total_price = match_quantity * resting_order.price;

        User &buyer = user_registry.at(user_id);
        User &seller = user_registry.at(resting_order.sender_id);

        if (buyer.balance < total_price) {
          spdlog::warn("User with ID {} does not have enough balance", user_id);
          return;
        };

        buyer.shares += match_quantity;
        buyer.balance -= total_price;

        seller.shares -= match_quantity;
        seller.balance += total_price;

        resting_order.quantity -= match_quantity;

        if (resting_order.quantity == 0) {
          spdlog::info("Order with ID {} has a quantity of {}. Erasing...",
                       resting_order.order_id, resting_order.quantity);
          sell_side.begin()->second.pop_front();
        }

        uint32_t match_price = sell_side.begin()->first;
        if (sell_side.begin()->second.empty()) {
          sell_side.erase(match_price);
        }

        int leftover_quantity = quantity - match_quantity;
        if (leftover_quantity > 0) {
          Order leftovers_order =
              Order(order_id, user_id, is_buy, price, leftover_quantity);

          order_registry[order_id] = leftovers_order;
          buy_side[price].push_back(std::move(leftovers_order));
          spdlog::info("Added order with ID {} to sell side", order_id);
        }

      } else {
        // NO trade
        // Order(order_id, sender_id, is_buy, price, quantity)
        Order order = Order(order_id, user_id, is_buy, price, quantity);
        order_registry[order_id] = order;
        buy_side[price].push_back(std::move(order));
        spdlog::info("Added order with ID {} to buy side", order_id);
      }

    } else {
      uint8_t is_trade = !buy_side.empty() && price <= buy_side.begin()->first;

      if (is_trade) {
        Order &resting_order = buy_side.begin()->second.front();
        int match_quantity = std::min(quantity, resting_order.quantity);
        double total_price = match_quantity * resting_order.price;

        User &seller = user_registry.at(user_id);
        User &buyer = user_registry.at(resting_order.sender_id);

        seller.shares -= match_quantity;
        seller.balance += total_price;

        buyer.shares += match_quantity;
        buyer.balance -= total_price;

        resting_order.quantity -= match_quantity;

        if (resting_order.quantity == 0) {
          spdlog::info("Order with ID {} has a quantity of {}. Erasing...",
                       resting_order.order_id, resting_order.quantity);
          buy_side.begin()->second.pop_front();
        }

        if (buy_side.at(price).size() == 0) {
          buy_side.erase(price);
        }

      } else {
        // No trade
        // Order(order_id, sender_id, is_buy, price, quantity)
        Order order = Order(order_id, user_id, is_buy, price, quantity);

        order_registry[order_id] = order;
        sell_side[price].push_back(std::move(order));
        spdlog::info("Added order with ID {} to sell side", order_id);
      }
    }
  }

  void cancel_order(uint64_t id) {
    // Logic goes here
  }

  void match_orders() {
    // Logic goes here
  }
};
