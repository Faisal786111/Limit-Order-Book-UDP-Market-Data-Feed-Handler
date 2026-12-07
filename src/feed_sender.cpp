#include "market_message.hpp"
#include <arpa/inet.h>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

int main(int argc, char** argv) {
    const char* group = argc > 1 ? argv[1] : "239.10.10.10";
    const int port = argc > 2 ? std::atoi(argv[2]) : 5000;
    const int count = argc > 3 ? std::atoi(argv[3]) : 1000;
    int fd = socket(AF_INET, SOCK_DGRAM, 0); if (fd < 0) { perror("socket"); return 1; }
    sockaddr_in dest{}; dest.sin_family = AF_INET; dest.sin_port = htons(port);
    if (inet_pton(AF_INET, group, &dest.sin_addr) != 1) { std::cerr << "Invalid multicast group\n"; close(fd); return 1; }
    unsigned char ttl = 1; setsockopt(fd, IPPROTO_IP, IP_MULTICAST_TTL, &ttl, sizeof(ttl));
    for (int i = 1; i <= count; ++i) {
        lob::MarketMessage msg{}; msg.sequence = static_cast<std::uint64_t>(i); msg.type = 1;
        msg.side = (i % 2 == 0) ? 0 : 1; msg.order_id = static_cast<std::uint64_t>(i);
        msg.price = 10000 + (i % 20) * 5; msg.quantity = 10 + (i % 50);
        if (sendto(fd, &msg, sizeof(msg), 0, reinterpret_cast<sockaddr*>(&dest), sizeof(dest)) < 0) perror("sendto");
        std::this_thread::sleep_for(std::chrono::microseconds(100));
    }
    std::cout << "Sent " << count << " simulated market-data messages to " << group << ':' << port << '\n';
    close(fd); return 0;
}
