#include "snes/header.hpp"
#include "snes/rom_image.hpp"

#include <cassert>
#include <cstdint>
#include <vector>

int main() {
    snes::RomImage plain(std::vector<std::uint8_t>(1024, 0));
    assert(!plain.has_copier_header());
    assert(plain.size() == 1024);

    snes::RomImage copier(std::vector<std::uint8_t>(1536, 0));
    assert(copier.has_copier_header());
    assert(copier.size() == 1024);

    std::vector<std::uint8_t> bytes(0x8000, 0);
    const std::size_t header = 0x7fc0;
    const char title[] = "TEST ROM";
    for (std::size_t i = 0; i < 8; ++i) bytes[header + i] = static_cast<std::uint8_t>(title[i]);
    bytes[header + 0x15] = 0x20;
    snes::RomImage test(std::move(bytes));
    const auto parsed = snes::inspect_header(test);
    assert(parsed.title == "TEST ROM");
    assert(parsed.mapping == snes::Mapping::LoROM);
}
