// order_map.hpp
// Robin Hood open-addressing hash map for order_ref -> (price, qty, side).
// Fixed capacity, no heap allocation; power-of-2 size for fast modulo.

#ifndef ITCH_ORDER_MAP_HPP
#define ITCH_ORDER_MAP_HPP

#include <array>
#include <cstdint>

namespace itch {

struct OrderEntry {
    std::uint64_t order_ref{0};
    std::int64_t  price{0};
    std::uint32_t qty{0};
    std::uint8_t  side{0};  // 'B' or 'S'
};

template <std::size_t Capacity>
class OrderMap {
public:
    static_assert(Capacity > 0 && (Capacity & (Capacity - 1)) == 0,
                  "Capacity must be a power of 2");

    OrderMap() { dist_.fill(-1); }

    // Insert or update an entry. Returns true if inserted, false if table full.
    bool insert(OrderEntry entry) noexcept;

    // Find entry by order_ref. Returns pointer to slot or nullptr if not found.
    OrderEntry* find(std::uint64_t order_ref) noexcept;
    const OrderEntry* find(std::uint64_t order_ref) const noexcept;

    // Remove entry by order_ref. Returns true if found and removed.
    bool erase(std::uint64_t order_ref) noexcept;

    std::size_t size() const noexcept { return size_; }

private:
    static constexpr int EMPTY = -1;

    std::size_t bucket(std::uint64_t key) const noexcept {
        return key & (Capacity - 1);
    }

    std::array<OrderEntry, Capacity> slots_{};
    std::array<int8_t, Capacity>    dist_{};  // probe distance from home; EMPTY = -1
    std::size_t                     size_{0};
};

template <std::size_t Capacity>
bool OrderMap<Capacity>::insert(OrderEntry entry) noexcept {
    std::size_t idx = bucket(entry.order_ref);
    int         d   = 0;

    for (;;) {
        if (dist_[idx] == EMPTY) {
            slots_[idx] = entry;
            dist_[idx]  = static_cast<int8_t>(d);
            ++size_;
            return true;
        }
        if (slots_[idx].order_ref == entry.order_ref) {
            slots_[idx] = entry;
            return true;
        }
        // Robin Hood: if current occupant has traveled less than us, swap and continue
        // with the displaced entry.
        if (dist_[idx] < d) {
            OrderEntry tmp = slots_[idx];
            int8_t     td  = dist_[idx];
            slots_[idx] = entry;
            dist_[idx]  = static_cast<int8_t>(d);
            entry       = tmp;
            d           = static_cast<int>(td);
        }
        ++d;
        idx = (idx + 1) & (Capacity - 1);
        if (d >= static_cast<int>(Capacity)) {
            return false;  // table full
        }
    }
}

template <std::size_t Capacity>
OrderEntry* OrderMap<Capacity>::find(std::uint64_t order_ref) noexcept {
    return const_cast<OrderEntry*>(static_cast<const OrderMap*>(this)->find(order_ref));
}

template <std::size_t Capacity>
const OrderEntry* OrderMap<Capacity>::find(std::uint64_t order_ref) const noexcept {
    std::size_t idx = bucket(order_ref);
    int         d   = 0;

    while (dist_[idx] != EMPTY) {
        if (dist_[idx] > d) {
            break;  // Robin Hood: would have been swapped if present
        }
        if (slots_[idx].order_ref == order_ref) {
            return &slots_[idx];
        }
        ++d;
        idx = (idx + 1) & (Capacity - 1);
        if (d >= static_cast<int>(Capacity)) {
            break;
        }
    }
    return nullptr;
}

template <std::size_t Capacity>
bool OrderMap<Capacity>::erase(std::uint64_t order_ref) noexcept {
    std::size_t idx = bucket(order_ref);
    int         d   = 0;

    while (dist_[idx] != EMPTY) {
        if (dist_[idx] > d) {
            break;
        }
        if (slots_[idx].order_ref == order_ref) {
            dist_[idx] = EMPTY;
            --size_;
            // Backward shift: fill hole so that find() still finds all remaining keys.
            // An entry at "next" with distance d has home = (next - d + Capacity) % Capacity.
            // It can be moved to hole if hole lies in [home, next] in probe order (mod Capacity).
            std::size_t hole  = idx;
            std::size_t count = 0;
            while (count < Capacity) {
                ++count;
                std::size_t next = (hole + 1) & (Capacity - 1);
                if (dist_[next] == EMPTY) {
                    break;
                }
                int         d_next = dist_[next];
                std::size_t home   = (next + Capacity - static_cast<std::size_t>(d_next)) & (Capacity - 1);
                std::size_t dist_home_to_hole = (hole + Capacity - home) & (Capacity - 1);
                if (dist_home_to_hole <= static_cast<std::size_t>(d_next)) {
                    slots_[hole] = slots_[next];
                    dist_[hole]  = static_cast<int8_t>(d_next - 1);
                    dist_[next]  = EMPTY;
                    hole         = next;
                } else {
                    break;
                }
            }
            return true;
        }
        ++d;
        idx = (idx + 1) & (Capacity - 1);
        if (d >= static_cast<int>(Capacity)) {
            break;
        }
    }
    return false;
}

}  // namespace itch

#endif  // ITCH_ORDER_MAP_HPP
