// lob_engine.hpp
// Ties together decoder, order map, and price ladder into a LOB engine.

#ifndef ITCH_LOB_ENGINE_HPP
#define ITCH_LOB_ENGINE_HPP

#include "itch/order_map.hpp"
#include "itch/price_ladder.hpp"

#include <cstddef>
#include <span>

namespace itch {

class LOBEngine {
public:
    using MapType = OrderMap<1u << 20>;  // example fixed capacity

    LOBEngine() = default;

    void process_message(std::span<const std::byte> raw) noexcept;

    const LOB& lob() const noexcept { return lob_; }

private:
    LOB     lob_{};
    MapType order_map_{};
};

}  // namespace itch

#endif  // ITCH_LOB_ENGINE_HPP
