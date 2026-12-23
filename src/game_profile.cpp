#include "snes/game_profile.hpp"

#include <array>

namespace snes {
namespace {
constexpr std::array<GameProfile, 2> profiles{{
    {"super-mario-world-us", "Super Mario World (USA)", 0x80000, 0x5f25,
     0x20, 0x02, 0x09, 0x01, 0x01, 0x00, 0x8000},
    {"super-turrican-us", "Super Turrican (USA)", 0x80000, 0x7b85,
     0x20, 0x00, 0x09, 0x00, 0x01, 0x00, 0x8040}
}};
} // namespace

const GameProfile* identify_game_profile(
    const CartridgeHeader& h, std::size_t rom_size) noexcept {
    for (const auto& profile : profiles) {
        if (rom_size == profile.rom_size &&
            h.checksum == profile.checksum &&
            h.map_mode == profile.map_mode &&
            h.cartridge_type == profile.cartridge_type &&
            h.rom_size_code == profile.rom_size_code &&
            h.ram_size_code == profile.ram_size_code &&
            h.region_code == profile.region_code &&
            h.version == profile.version &&
            h.reset_vector == profile.reset_vector) {
            return &profile;
        }
    }
    return nullptr;
}

} // namespace snes
