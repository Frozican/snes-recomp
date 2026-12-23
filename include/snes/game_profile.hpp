#pragma once

#include "snes/header.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace snes {

struct GameProfile {
    std::string_view id;
    std::string_view title;
    std::size_t rom_size;
    std::uint16_t checksum;
    std::uint8_t map_mode;
    std::uint8_t cartridge_type;
    std::uint8_t rom_size_code;
    std::uint8_t ram_size_code;
    std::uint8_t region_code;
    std::uint8_t version;
    std::uint16_t reset_vector;
};

// Matches known header fingerprints. This is a profile candidate, not a
// cryptographic ROM identity check; use a full-file hash for exact revisions.
[[nodiscard]] const GameProfile* identify_game_profile(
    const CartridgeHeader& header, std::size_t rom_size) noexcept;

} // namespace snes
