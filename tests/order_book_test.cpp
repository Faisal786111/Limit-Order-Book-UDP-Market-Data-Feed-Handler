#include "order_book.hpp"
#include <cassert>
#include <iostream>
int main() {
    using namespace lob;
    OrderBook b;
    assert(b.add_order({1, Side::Sell, 10100, 10}));
    assert(b.add_order({2, Side::Sell, 10100, 5}));
    assert(b.add_order({3, Side::Buy, 10000, 7}));
    assert(b.order_count() == 3);
    assert(b.add_order({4, Side::Buy, 10100, 12}));
    assert(b.last_trades().size() == 2);
    assert(b.last_trades()[0].resting_order_id == 1 && b.last_trades()[0].quantity == 10);
    assert(b.last_trades()[1].resting_order_id == 2 && b.last_trades()[1].quantity == 2);
    assert(b.order_count() == 2); // order 2 has 3 remaining; order 3 remains
    assert(b.cancel_order(2));
    assert(!b.cancel_order(2));
    assert(!b.add_order({3, Side::Buy, 9999, 1})); // duplicate live ID
    assert(b.modify_order(3, 9900, 4));
    auto bids = b.bids(); assert(bids.size() == 1 && bids[0].price == 9900 && bids[0].quantity == 4);
    assert(!b.add_order({99, Side::Buy, -1, 1}));
    std::cout << "All order-book tests passed.\n";
}
