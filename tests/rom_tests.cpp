#include "snes/disassembler.hpp"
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

    std::vector<std::uint8_t> bytes(0x8000, 0xEA);
    const std::size_t header = 0x7FC0;
    const char title[] = "TEST ROM";
    for (std::size_t i = 0; i < 8; ++i) bytes[header + i] = static_cast<std::uint8_t>(title[i]);
    bytes[header + 0x15] = 0x20;
    bytes[header + 0x3D] = 0x00;
    bytes[header + 0x3E] = 0x80;
    bytes[0] = 0xA9; bytes[1] = 0x42; // LDA #$42
    bytes[2] = 0xD0; bytes[3] = 0xFC; // BNE back to $008000
    snes::RomImage test(std::move(bytes));
    const auto parsed = snes::inspect_header(test);
    assert(parsed.title == "TEST ROM");
    assert(parsed.mapping == snes::Mapping::LoROM);

    const auto dis = snes::disassemble_lorom(test, 2);
    assert(dis.instructions.size() == 2);
    assert(dis.instructions[0].mnemonic == "LDA");
    assert(dis.instructions[0].operand == "$42");
    assert(dis.instructions[1].has_static_target);
    assert(dis.instructions[1].target == 0x008000);
}
