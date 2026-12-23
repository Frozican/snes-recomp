#include "snes/header.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace snes {
namespace {
std::uint16_t read16(std::span<const std::uint8_t> data, std::size_t at) {
    return static_cast<std::uint16_t>(data[at] | (static_cast<std::uint16_t>(data[at + 1]) << 8U));
}

Mapping mapping_from_mode(std::uint8_t mode) {
    switch (mode & 0x0fU) {
        case 0x0: return Mapping::LoROM;
        case 0x1: return Mapping::HiROM;
        case 0x5: return Mapping::ExHiROM;
        default: return Mapping::Unknown;
    }
}

std::string clean_title(std::span<const std::uint8_t> data, std::size_t start) {
    std::string title;
    title.reserve(21);
    for (std::size_t i = 0; i < 21; ++i) {
        const auto ch = static_cast<unsigned char>(data[start + i]);
        title.push_back((ch >= 32 && ch <= 126) ? static_cast<char>(ch) : ' ');
    }
    while (!title.empty() && std::isspace(static_cast<unsigned char>(title.back()))) title.pop_back();
    return title;
}
} // namespace

CartridgeHeader inspect_header(const RomImage& rom) {
    const auto data = rom.bytes();
    // Header locations are candidates, not proof: homebrew and unusual mappings
    // can require scoring multiple candidates using reset vectors and checksums.
    constexpr std::size_t lorom = 0x7fc0;
    constexpr std::size_t hirom = 0xffc0;
    constexpr std::size_t exhirom = 0x40ffc0;

    std::size_t at = lorom;
    if (data.size() > hirom + 0x40 && data[hirom + 0x15] % 16U == 1U) at = hirom;
    if (data.size() > exhirom + 0x40 && data[exhirom + 0x15] % 16U == 5U) at = exhirom;
    if (data.size() < at + 0x40) throw std::runtime_error("ROM is too small for the selected internal-header candidate.");

    CartridgeHeader h;
    h.file_offset = rom.data_offset() + at;
    h.title = clean_title(data, at);
    h.map_mode = data[at + 0x15];
    h.cartridge_type = data[at + 0x16];
    h.rom_size_code = data[at + 0x17];
    h.ram_size_code = data[at + 0x18];
    h.region_code = data[at + 0x19];
    h.version = data[at + 0x1b];
    h.checksum_complement = read16(data, at + 0x1c);
    h.checksum = read16(data, at + 0x1e);
    h.mapping = mapping_from_mode(h.map_mode);
    return h;
}

const char* mapping_name(Mapping mapping) noexcept {
    switch (mapping) {
        case Mapping::LoROM: return "LoROM";
        case Mapping::HiROM: return "HiROM";
        case Mapping::ExHiROM: return "ExHiROM";
        default: return "Unknown";
    }
}
} // namespace snes
