#include "order_book.hpp"
#include <algorithm>
#include <optional>

namespace lob {
const char* to_string(Side side) { return side == Side::Buy ? "BUY" : "SELL"; }
void OrderBook::clear() { bids_.clear(); asks_.clear(); locations_.clear(); last_trades_.clear(); }
void OrderBook::erase_empty_level(Side side, std::int64_t price) {
    if (side == Side::Buy) { auto it = bids_.find(price); if (it != bids_.end() && it->second.empty()) bids_.erase(it); }
    else { auto it = asks_.find(price); if (it != asks_.end() && it->second.empty()) asks_.erase(it); }
}
void OrderBook::refresh_location(const Order& order) { locations_[order.id] = {order.side, order.price}; }
bool OrderBook::add_order(Order incoming) {
    last_trades_.clear();
    if (incoming.id == 0 || incoming.price <= 0 || incoming.quantity == 0 || locations_.count(incoming.id)) return false;
    auto match_against = [&](auto& opposite) {
        while (incoming.quantity > 0 && !opposite.empty()) {
            auto level = opposite.begin();
            const bool crosses = incoming.side == Side::Buy ? incoming.price >= level->first : incoming.price <= level->first;
            if (!crosses) break;
            auto& queue = level->second;
            while (incoming.quantity > 0 && !queue.empty()) {
                Order& resting = queue.front();
                const std::uint32_t executed = std::min(incoming.quantity, resting.quantity);
                last_trades_.push_back({resting.id, incoming.id, resting.price, executed});
                incoming.quantity -= executed;
                resting.quantity -= executed;
                if (resting.quantity == 0) { locations_.erase(resting.id); queue.pop_front(); }
            }
            if (queue.empty()) opposite.erase(level);
        }
    };
    if (incoming.side == Side::Buy) match_against(asks_); else match_against(bids_);
    if (incoming.quantity > 0) {
        if (incoming.side == Side::Buy) bids_[incoming.price].push_back(incoming);
        else asks_[incoming.price].push_back(incoming);
        refresh_location(incoming);
    }
    return true;
}
bool OrderBook::cancel_order(std::uint64_t id) {
    auto loc = locations_.find(id); if (loc == locations_.end()) return false;
    const auto side = loc->second.side; const auto price = loc->second.price;
    auto remove_from = [&](auto& book) {
        auto level = book.find(price); if (level == book.end()) return false;
        auto& q = level->second;
        auto order = std::find_if(q.begin(), q.end(), [id](const Order& o) { return o.id == id; });
        if (order == q.end()) return false;
        q.erase(order); return true;
    };
    const bool removed = side == Side::Buy ? remove_from(bids_) : remove_from(asks_);
    if (!removed) return false;
    locations_.erase(loc); erase_empty_level(side, price); return true;
}
bool OrderBook::modify_order(std::uint64_t id, std::int64_t price, std::uint32_t quantity) {
    auto loc = locations_.find(id); if (loc == locations_.end() || price <= 0 || quantity == 0) return false;
    auto extract_from = [&](auto& book) -> std::optional<Order> {
        auto level = book.find(loc->second.price); if (level == book.end()) return std::nullopt;
        auto it = std::find_if(level->second.begin(), level->second.end(), [id](const Order& o) { return o.id == id; });
        if (it == level->second.end()) return std::nullopt;
        Order value = *it; level->second.erase(it); return value;
    };
    auto extracted = loc->second.side == Side::Buy ? extract_from(bids_) : extract_from(asks_);
    if (!extracted) return false;
    Order updated = *extracted; erase_empty_level(updated.side, updated.price); locations_.erase(id);
    // A modification loses time priority: re-enter as a new order at the back of its price queue.
    updated.price = price; updated.quantity = quantity; return add_order(updated);
}
template<class Book> std::vector<Level> OrderBook::snapshot(const Book& book, std::size_t depth) {
    std::vector<Level> out; out.reserve(std::min(depth, book.size()));
    for (const auto& entry : book) { if (out.size() == depth) break; std::uint64_t total = 0; for (const auto& o : entry.second) total += o.quantity; out.push_back({entry.first, total, entry.second.size()}); }
    return out;
}
std::vector<Level> OrderBook::bids(std::size_t depth) const { return snapshot(bids_, depth); }
std::vector<Level> OrderBook::asks(std::size_t depth) const { return snapshot(asks_, depth); }
} // namespace lob
