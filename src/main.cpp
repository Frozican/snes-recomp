#include "snes/disassembler.hpp"
#include "snes/header.hpp"
#include "snes/rom_image.hpp"

#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: snes-inspect <game.sfc|game.smc> [--disassemble]\n";
        return 2;
    }
    try {
        const auto rom = snes::RomImage::load(argv[1]);
        const auto h = snes::inspect_header(rom);
        std::cout << "File size: " << rom.size() << " bytes\n"
                  << "Copier header: " << (rom.has_copier_header() ? "yes" : "no") << "\n"
                  << "Title: " << h.title << "\n"
                  << "Mapping candidate: " << snes::mapping_name(h.mapping) << "\n"
                  << "Header confidence score: " << h.confidence_score << " / 13\n"
                  << "Map mode: 0x" << std::hex << std::setw(2) << std::setfill('0')
                  << static_cast<unsigned>(h.map_mode) << "\n"
                  << "Cartridge type: 0x" << std::setw(2) << static_cast<unsigned>(h.cartridge_type) << "\n"
                  << "ROM size code: 0x" << std::setw(2) << static_cast<unsigned>(h.rom_size_code) << "\n"
                  << "RAM size code: 0x" << std::setw(2) << static_cast<unsigned>(h.ram_size_code) << "\n"
                  << "Region code: 0x" << std::setw(2) << static_cast<unsigned>(h.region_code) << "\n"
                  << "Reset vector: 0x" << std::setw(4) << h.reset_vector << "\n"
                  << "Checksum/complement: 0x" << std::setw(4) << h.checksum
                  << " / 0x" << std::setw(4) << h.checksum_complement << "\n"
                  << "Complement relationship: " << (h.checksum_complement_valid ? "valid" : "invalid") << "\n";
        if (argc == 3 && std::string(argv[2]) == "--disassemble") {
            const auto dis = snes::disassemble_lorom(rom);
            std::cout << "\n65C816 disassembly (experimental, LoROM linear sweep)\n";
            for (const auto& warning : dis.warnings) std::cout << "WARNING: " << warning << "\n";
            for (const auto& line : dis.instructions) {
                std::cout << std::hex << std::uppercase << std::setw(6) << std::setfill('0') << line.pc
                          << "  ";
                for (const auto byte : line.bytes)
                    std::cout << std::setw(2) << static_cast<unsigned>(byte) << " ";
                std::cout << "  " << line.mnemonic << " " << line.operand << "\n";
            }
            std::cout << std::dec << "Decoded bytes: " << dis.decoded_bytes
                      << " | instructions: " << dis.instructions.size() << "\n";
        }
        std::cout << "Note: header scoring is heuristic; it is not full cartridge verification.\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
