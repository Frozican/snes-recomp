#include "snes/disassembler.hpp"
#include "snes/cpp_emitter.hpp"
#include "snes/game_profile.hpp"
#include "snes/header.hpp"
#include "snes/rom_image.hpp"

#include <exception>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: snes-inspect <game.sfc|game.smc> [--disassemble|--cfg|--profile|--emit-cpp]\n";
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

        const std::string mode = argc == 3 ? argv[2] : "";
        if (mode == "--profile") {
            const auto* profile = snes::identify_game_profile(h, rom.size());
            if (profile) {
                std::cout << "\nGame profile candidate: " << profile->title
                          << "\nProfile ID: " << profile->id
                          << "\nStatus: header fingerprint matched; native reconstruction is not implemented yet.\n";
            } else {
                std::cout << "\nNo known game profile matched this header fingerprint.\n";
            }
        } else if (mode == "--emit-cpp") {
            const auto analysis = snes::analyze_lorom_control_flow(rom);
            std::vector<snes::DisassemblyLine> block;
            std::uint32_t expected = analysis.start_pc;
            for (const auto& line : analysis.instructions) {
                if (line.pc != expected || line.is_control_flow) break;
                block.push_back(line);
                expected = (line.pc & 0xFF0000U) | static_cast<std::uint16_t>(
                    static_cast<std::uint16_t>(line.pc) + line.length);
            }
            const auto emitted = snes::emit_cpp_basic_block(block);
            if (!emitted.supported) {
                std::cerr << "No native C++ block emitted.\\n";
                for (const auto& diagnostic : emitted.diagnostics)
                    std::cerr << "  " << diagnostic << "\\n";
                return 3;
            }
            std::cout << emitted.source;
        } else if (mode == "--disassemble" || mode == "--cfg") {
            const auto dis = mode == "--cfg"
                ? snes::analyze_lorom_control_flow(rom)
                : snes::disassemble_lorom(rom);
            std::cout << "\n65C816 " << (mode == "--cfg" ? "reachable-code analysis" : "linear disassembly") << "\n";
            for (const auto& warning : dis.warnings) std::cout << "WARNING: " << warning << "\n";
            for (const auto& line : dis.instructions) {
                std::cout << std::hex << std::uppercase << std::setw(6) << std::setfill('0') << line.pc << "  ";
                for (const auto byte : line.bytes) std::cout << std::setw(2) << static_cast<unsigned>(byte) << " ";
                std::cout << "  " << line.mnemonic << " " << line.operand << "\n";
            }
            if (mode == "--cfg") {
                std::cout << "\nControl-flow edges: " << std::dec << dis.edges.size() << "\n";
                for (const auto& edge : dis.edges) {
                    const char* kind = "fallthrough";
                    switch (edge.kind) {
                        case snes::FlowEdgeKind::ConditionalBranch: kind = "conditional"; break;
                        case snes::FlowEdgeKind::UnconditionalBranch: kind = "jump"; break;
                        case snes::FlowEdgeKind::Call: kind = "call"; break;
                        case snes::FlowEdgeKind::Indirect: kind = "indirect/unresolved"; break;
                        case snes::FlowEdgeKind::Return: kind = "return/stop"; break;
                        case snes::FlowEdgeKind::Fallthrough: break;
                    }
                    std::cout << "  " << std::hex << edge.from << " -> ";
                    if (edge.resolved) std::cout << edge.to;
                    else std::cout << "??????";
                    std::cout << " [" << kind << "]\n";
                }
            }
            std::cout << std::dec << "Decoded bytes: " << dis.decoded_bytes
                      << " | instructions: " << dis.instructions.size() << "\n";
        } else if (!mode.empty()) {
            std::cerr << "Unknown option: " << mode << "\n";
            return 2;
        }
        std::cout << "Note: header scoring is heuristic; it is not full cartridge verification.\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
