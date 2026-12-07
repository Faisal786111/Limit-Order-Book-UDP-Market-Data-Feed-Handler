#pragma once
#include <cstdint>
namespace lob {
// Local-demo wire format. For production, define byte order, versioning and authentication explicitly.
#pragma pack(push, 1)
struct MarketMessage {
    std::uint64_t sequence;
    std::uint8_t type;       // 1 = add, 2 = cancel
    std::uint8_t side;       // 0 = buy, 1 = sell
    std::uint64_t order_id;
    std::int64_t price;
    std::uint32_t quantity;
};
#pragma pack(pop)
static_assert(sizeof(MarketMessage) == 30, "Unexpected market message layout");
}
