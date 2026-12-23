#include "snes/header.hpp"

#include <array>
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

struct Candidate {
    std::size_t offset;
    std::uint8_t expected_mode;
    Mapping mapping;
};

int score(std::span<const std::uint8_t> data, const Candidate& c) {
    if (data.size() < c.offset + 0x40) return -1;
    const auto p = c.offset;
    int result = 0;
    const auto mode = data[p + 0x15];
    const auto complement = read16(data, p + 0x1c);
    const auto checksum = read16(data, p + 0x1e);
    const auto reset = read16(data, p + 0x3c);

    if ((mode & 0x0fU) == c.expected_mode) result += 4;
    if (static_cast<std::uint16_t>(complement ^ checksum) == 0xffffU) result += 3;
    if (reset >= 0x8000U && reset != 0xffffU) result += 3;
    if (clean_title(data, p).size() >= 4) result += 2;
    if (data[p + 0x17] <= 0x0dU) result += 1;
    return result;
}
} // namespace

CartridgeHeader inspect_header(const RomImage& rom) {
    const auto data = rom.bytes();
    constexpr std::array<Candidate, 3> candidates{{
        {0x7fc0, 0x0, Mapping::LoROM},
        {0xffc0, 0x1, Mapping::HiROM},
        {0x40ffc0, 0x5, Mapping::ExHiROM}
    }};

    const Candidate* selected = nullptr;
    int best_score = -1;
    for (const auto& candidate : candidates) {
        const int candidate_score = score(data, candidate);
        if (candidate_score > best_score) {
            best_score = candidate_score;
            selected = &candidate;
        }
    }
    if (!selected || best_score < 0) {
        throw std::runtime_error("ROM is too small for known SNES internal-header locations.");
    }

    const auto at = selected->offset;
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
    h.reset_vector = read16(data, at + 0x3c);
    h.confidence_score = best_score;
    h.checksum_complement_valid =
        static_cast<std::uint16_t>(h.checksum ^ h.checksum_complement) == 0xffffU;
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
