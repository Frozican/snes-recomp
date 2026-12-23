#include "snes/disassembler.hpp"
#include "snes/header.hpp"
#include "snes/rom_image.hpp"

#include <cassert>
#include <cstdint>
#include <vector>

static snes::RomImage make_test_rom() {
    std::vector<std::uint8_t> bytes(0x10000, 0xEA);
    const std::size_t header = 0x7FC0;
    const char title[] = "TEST ROM";
    for (std::size_t i = 0; i < 8; ++i) bytes[header + i] = static_cast<std::uint8_t>(title[i]);
    bytes[header + 0x15] = 0x20;
    bytes[header + 0x3D] = 0x00;
    bytes[header + 0x3E] = 0x80;
    // Reset entry: LDA #$42; BNE $008008; NOP; NOP; RTS
    bytes[0x0000] = 0xA9; bytes[0x0001] = 0x42;
    bytes[0x0002] = 0xD0; bytes[0x0003] = 0x04;
    bytes[0x0004] = 0xEA; bytes[0x0005] = 0xEA;
    bytes[0x0006] = 0x60;
    // Target: JSR $8010; BRA $8016
    bytes[0x0008] = 0x20; bytes[0x0009] = 0x10; bytes[0x000A] = 0x80;
    bytes[0x000B] = 0x80; bytes[0x000C] = 0x09;
    // Subroutine: RTS
    bytes[0x0010] = 0x60;
    // Separate destination reached by branch
    bytes[0x0016] = 0xDB;
    return snes::RomImage(std::move(bytes));
}

int main() {
    snes::RomImage plain(std::vector<std::uint8_t>(1024, 0));
    assert(!plain.has_copier_header());
    assert(plain.size() == 1024);
    snes::RomImage copier(std::vector<std::uint8_t>(1536, 0));
    assert(copier.has_copier_header());
    assert(copier.size() == 1024);

    const auto test = make_test_rom();
    const auto parsed = snes::inspect_header(test);
    assert(parsed.title == "TEST ROM");
    assert(parsed.mapping == snes::Mapping::LoROM);

    const auto linear = snes::disassemble_lorom(test, 2);
    assert(linear.instructions.size() == 2);
    assert(linear.instructions[0].mnemonic == "LDA");
    assert(linear.instructions[0].operand == "$42");
    assert(linear.instructions[1].has_static_target);
    assert(linear.instructions[1].target == 0x008008);

    const auto cfg = snes::analyze_lorom_control_flow(test, 100);
    assert(!cfg.instructions.empty());
    assert(!cfg.edges.empty());
    bool saw_conditional = false;
    bool saw_call = false;
    bool saw_return = false;
    for (const auto& edge : cfg.edges) {
        saw_conditional |= edge.kind == snes::FlowEdgeKind::ConditionalBranch;
        saw_call |= edge.kind == snes::FlowEdgeKind::Call;
        saw_return |= edge.kind == snes::FlowEdgeKind::Return;
    }
    assert(saw_conditional);
    assert(saw_call);
    assert(saw_return);

    auto wide_bytes = std::vector<std::uint8_t>(0x10000, 0xEA);
    const std::size_t h = 0x7FC0;
    for (std::size_t i=0;i<8;++i) wide_bytes[h+i]=static_cast<std::uint8_t>("WIDTHROM"[i]);
    wide_bytes[h+0x15]=0x20; wide_bytes[h+0x3D]=0x00; wide_bytes[h+0x3E]=0x80;
    wide_bytes[0]=0xC2; wide_bytes[1]=0x20;
    wide_bytes[2]=0xA9; wide_bytes[3]=0x34; wide_bytes[4]=0x12;
    wide_bytes[5]=0xDB;
    const snes::RomImage wide_rom(std::move(wide_bytes));
    const auto wide_cfg=snes::analyze_lorom_control_flow(wide_rom,20);
    bool saw_wide=false;
    for (const auto& ins:wide_cfg.instructions) if(ins.pc==0x008002&&ins.mnemonic=="LDA") saw_wide=ins.length==3&&ins.operand=="$1234";
    assert(saw_wide);

    auto narrow_bytes=std::vector<std::uint8_t>(0x10000,0xEA);
    for(std::size_t i=0;i<8;++i) narrow_bytes[h+i]=static_cast<std::uint8_t>("NARROW!!"[i]);
    narrow_bytes[h+0x15]=0x20; narrow_bytes[h+0x3D]=0x00; narrow_bytes[h+0x3E]=0x80;
    narrow_bytes[0]=0xC2; narrow_bytes[1]=0x20; narrow_bytes[2]=0xE2; narrow_bytes[3]=0x20;
    narrow_bytes[4]=0xA9; narrow_bytes[5]=0x7F; narrow_bytes[6]=0xDB;
    const snes::RomImage narrow_rom(std::move(narrow_bytes));
    const auto narrow_cfg=snes::analyze_lorom_control_flow(narrow_rom,20);
    bool saw_narrow=false;
    for(const auto& ins:narrow_cfg.instructions) if(ins.pc==0x008004&&ins.mnemonic=="LDA") saw_narrow=ins.length==2&&ins.operand=="$7F";
    assert(saw_narrow);
}
