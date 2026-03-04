// decoder.hpp
// Public API for NASDAQ TotalView-ITCH 5.0 message decoding.

#ifndef ITCH_DECODER_HPP
#define ITCH_DECODER_HPP

#include "itch/messages.hpp"

#include <cstddef>
#include <span>

namespace itch {

// Decode a System Event message ('S').
[[nodiscard]] SystemEventMessage decode_system_event(std::span<const std::byte> buf) noexcept;

// Decode an Add Order message ('A') from a raw ITCH buffer.
// Expects buf to contain the message type byte at offset 0 and the
// rest of the ITCH Add Order payload following the specification.
[[nodiscard]] AddOrderMessage decode_add_order(std::span<const std::byte> buf) noexcept;

}  // namespace itch

#endif  // ITCH_DECODER_HPP

