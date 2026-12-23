#pragma once

#include "snes/rom_image.hpp"
#include <cstddef>
#include <cstdint>
#include <string>

namespace snes {

enum class Mapping { LoROM, HiROM, ExHiROM, Unknown };

struct CartridgeHeader {
    std::size_t file_offset{};
    std::string title;
    std::uint8_t map_mode{};
    std::uint8_t cartridge_type{};
    std::uint8_t rom_size_code{};
    std::uint8_t ram_size_code{};
    std::uint8_t region_code{};
    std::uint8_t version{};
    std::uint16_t checksum_complement{};
    std::uint16_t checksum{};
    std::uint16_t reset_vector{};
    int confidence_score{};
    bool checksum_complement_valid{};
    Mapping mapping{Mapping::Unknown};
};

[[nodiscard]] CartridgeHeader inspect_header(const RomImage& rom);
[[nodiscard]] const char* mapping_name(Mapping mapping) noexcept;

} // namespace snes
