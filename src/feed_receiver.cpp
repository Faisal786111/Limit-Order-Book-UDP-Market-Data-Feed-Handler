#include "market_message.hpp"
#include "order_book.hpp"
#include <arpa/inet.h>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char** argv) {
    const char* group = argc > 1 ? argv[1] : "239.10.10.10";
    const int port = argc > 2 ? std::atoi(argv[2]) : 5000;
    int fd = socket(AF_INET, SOCK_DGRAM, 0); if (fd < 0) { perror("socket"); return 1; }
    int reuse = 1; setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    sockaddr_in local{}; local.sin_family = AF_INET; local.sin_port = htons(port); local.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(fd, reinterpret_cast<sockaddr*>(&local), sizeof(local)) < 0) { perror("bind"); close(fd); return 1; }
    ip_mreq membership{}; inet_pton(AF_INET, group, &membership.imr_multiaddr); membership.imr_interface.s_addr = htonl(INADDR_ANY);
    if (setsockopt(fd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &membership, sizeof(membership)) < 0) { perror("IP_ADD_MEMBERSHIP"); close(fd); return 1; }
    lob::OrderBook book; std::uint64_t expected = 1, received = 0, gaps = 0; lob::MarketMessage msg{};
    std::cout << "Listening on multicast " << group << ':' << port << " (Ctrl+C to stop)\n";
    while (true) {
        const auto n = recvfrom(fd, &msg, sizeof(msg), 0, nullptr, nullptr); if (n < 0) { perror("recvfrom"); break; }
        if (static_cast<std::size_t>(n) != sizeof(msg)) { std::cerr << "Discarding malformed packet\n"; continue; }
        ++received;
        if (msg.sequence != expected) { ++gaps; std::cerr << "Sequence gap: expected " << expected << ", received " << msg.sequence << '\n'; }
        expected = msg.sequence + 1;
        if (msg.type == 1) book.add_order({msg.order_id, msg.side == 0 ? lob::Side::Buy : lob::Side::Sell, msg.price, msg.quantity});
        else if (msg.type == 2) book.cancel_order(msg.order_id);
        if (received % 100 == 0) std::cout << "Received=" << received << " gaps=" << gaps << " live_orders=" << book.order_count() << '\n';
    }
    close(fd); return 0;
}
