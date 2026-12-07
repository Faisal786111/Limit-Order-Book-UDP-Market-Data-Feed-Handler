#include "order_book.hpp"
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>

int main(int argc, char** argv) {
    const std::uint64_t n = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1'000'000;
    lob::OrderBook book;
    const auto start = std::chrono::steady_clock::now();
    for (std::uint64_t i = 1; i <= n; ++i) {
        const auto side = (i % 2 == 0) ? lob::Side::Buy : lob::Side::Sell;
        // Non-crossing prices keep the benchmark focused on order insertion/book maintenance.
        const std::int64_t price = side == lob::Side::Buy ? 9000 + static_cast<std::int64_t>(i % 100) : 11000 + static_cast<std::int64_t>(i % 100);
        book.add_order({i, side, price, 100});
    }
    const auto end = std::chrono::steady_clock::now();
    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    const double seconds = static_cast<double>(ns) / 1e9;
    std::cout << "Orders processed: " << n << "\nLive orders: " << book.order_count()
              << "\nElapsed: " << std::fixed << std::setprecision(3) << seconds << " s"
              << "\nThroughput: " << std::setprecision(0) << (n / seconds) << " orders/s"
              << "\nAverage insertion time: " << std::setprecision(1) << (static_cast<double>(ns) / n) << " ns/order\n";
    return 0;
}
