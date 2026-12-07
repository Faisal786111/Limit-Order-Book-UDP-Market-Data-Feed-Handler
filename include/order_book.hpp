#pragma once
#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace lob {
enum class Side : std::uint8_t { Buy = 0, Sell = 1 };
struct Order { std::uint64_t id; Side side; std::int64_t price; std::uint32_t quantity; };
struct Trade { std::uint64_t resting_order_id; std::uint64_t incoming_order_id; std::int64_t price; std::uint32_t quantity; };
struct Level { std::int64_t price; std::uint64_t quantity; std::size_t order_count; };

class OrderBook {
public:
    bool add_order(Order order);
    bool cancel_order(std::uint64_t order_id);
    bool modify_order(std::uint64_t order_id, std::int64_t new_price, std::uint32_t new_quantity);
    const std::vector<Trade>& last_trades() const { return last_trades_; }
    std::vector<Level> bids(std::size_t depth = 10) const;
    std::vector<Level> asks(std::size_t depth = 10) const;
    std::size_t order_count() const { return locations_.size(); }
    void clear();
private:
    using Queue = std::deque<Order>;
    std::map<std::int64_t, Queue, std::greater<std::int64_t>> bids_;
    std::map<std::int64_t, Queue> asks_;
    struct Location { Side side; std::int64_t price; };
    std::unordered_map<std::uint64_t, Location> locations_;
    std::vector<Trade> last_trades_;
    void erase_empty_level(Side side, std::int64_t price);
    void refresh_location(const Order& order);
    template<class Book> static std::vector<Level> snapshot(const Book& book, std::size_t depth);
};
const char* to_string(Side side);
} // namespace lob
