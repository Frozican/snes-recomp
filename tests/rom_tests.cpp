#include "snes/disassembler.hpp"
#include "snes/cpp_emitter.hpp"
#include "snes/game_profile.hpp"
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

    auto make_profile_rom = [](const char* title, std::uint8_t cart, std::uint8_t ram,
                                std::uint16_t checksum, std::uint16_t complement,
                                std::uint16_t reset) {
        std::vector<std::uint8_t> bytes(0x80000, 0xFF);
        const std::size_t p = 0x7FC0;
        for (std::size_t i = 0; i < 21; ++i) {
            if (title[i] == '\0') break;
            bytes[p + i] = static_cast<std::uint8_t>(title[i]);
        }
        bytes[p + 0x15] = 0x20;
        bytes[p + 0x16] = cart;
        bytes[p + 0x17] = 0x09;
        bytes[p + 0x18] = ram;
        bytes[p + 0x19] = 0x01;
        bytes[p + 0x1B] = 0x00;
        bytes[p + 0x1C] = static_cast<std::uint8_t>(complement & 0xFF);
        bytes[p + 0x1D] = static_cast<std::uint8_t>(complement >> 8);
        bytes[p + 0x1E] = static_cast<std::uint8_t>(checksum & 0xFF);
        bytes[p + 0x1F] = static_cast<std::uint8_t>(checksum >> 8);
        bytes[p + 0x3C] = static_cast<std::uint8_t>(reset & 0xFF);
        bytes[p + 0x3D] = static_cast<std::uint8_t>(reset >> 8);
        return snes::RomImage(std::move(bytes));
    };
    const auto smw_rom = make_profile_rom("SUPER MARIOWORLD", 0x02, 0x01, 0x5F25, 0xA0DA, 0x8000);
    const auto smw_header = snes::inspect_header(smw_rom);
    const auto* smw_profile = snes::identify_game_profile(smw_header, smw_rom.size());
    assert(smw_profile && smw_profile->id == "super-mario-world-us");

    const auto turrican_rom = make_profile_rom("SUPER TURRICAN", 0x00, 0x00, 0x7B85, 0x847A, 0x8040);
    const auto turrican_header = snes::inspect_header(turrican_rom);
    const auto* turrican_profile = snes::identify_game_profile(turrican_header, turrican_rom.size());
    assert(turrican_profile && turrican_profile->id == "super-turrican-us");

    snes::DisassemblyLine emit_and;
    emit_and.pc = 0x008010; emit_and.opcode = 0x29; emit_and.length = 2;
    emit_and.mnemonic = "AND"; emit_and.bytes = {0x29, 0x0F};
    const auto and_emitted = snes::emit_cpp_basic_block({emit_and});
    assert(and_emitted.supported);
    assert(and_emitted.source.find("s.a & 15") != std::string::npos);
    assert(and_emitted.source.find("snes_set_nz") != std::string::npos);

    snes::DisassemblyLine emit_cmp;
    emit_cmp.pc = 0x008020; emit_cmp.opcode = 0xC9; emit_cmp.length = 3;
    emit_cmp.mnemonic = "CMP"; emit_cmp.bytes = {0xC9, 0x34, 0x12};
    const auto cmp_emitted = snes::emit_cpp_basic_block({emit_cmp});
    assert(cmp_emitted.supported);
    assert(cmp_emitted.source.find("snes_compare(s, s.a, 4660, 65535)") != std::string::npos);

    snes::DisassemblyLine emit_adc;
    emit_adc.pc = 0x008038; emit_adc.opcode = 0x69; emit_adc.length = 2;
    emit_adc.mnemonic = "ADC"; emit_adc.bytes = {0x69, 0x01};
    const auto adc_emitted = snes::emit_cpp_basic_block({emit_adc});
    assert(adc_emitted.supported);
    assert(adc_emitted.source.find("snes_adc_sbc(s, 1U, 255U, false)") != std::string::npos);
    assert(adc_emitted.source.find("decimal_carry") != std::string::npos);

    snes::DisassemblyLine emit_sbc;
    emit_sbc.pc = 0x008039; emit_sbc.opcode = 0xE9; emit_sbc.length = 3;
    emit_sbc.mnemonic = "SBC"; emit_sbc.bytes = {0xE9, 0x00, 0x80};
    const auto sbc_emitted = snes::emit_cpp_basic_block({emit_sbc});
    assert(sbc_emitted.supported);
    assert(sbc_emitted.source.find("snes_adc_sbc(s, 32768U, 65535U, true)") != std::string::npos);

    snes::DisassemblyLine emit_bit;
    emit_bit.pc = 0x008030; emit_bit.opcode = 0x89; emit_bit.length = 2;
    emit_bit.mnemonic = "BIT"; emit_bit.bytes = {0x89, 0x80};
    const auto bit_emitted = snes::emit_cpp_basic_block({emit_bit});
    assert(bit_emitted.supported);
    assert(bit_emitted.source.find("s.a & 128") != std::string::npos);


    // The experimental native emitter accepts only a contiguous, straight-line subset.
    snes::DisassemblyLine emit_bne;
    emit_bne.pc = 0x008090; emit_bne.opcode = 0xD0; emit_bne.length = 2;
    emit_bne.mnemonic = "BNE"; emit_bne.bytes = {0xD0, 0xFE};
    emit_bne.is_control_flow = true;
    const auto bne_emitted = snes::emit_cpp_basic_block({emit_bne});
    assert(bne_emitted.supported);
    assert(bne_emitted.source.find("if ((s.p & 0x02U) == 0) return 32912U") != std::string::npos);
    assert(bne_emitted.source.find("return 32800U") != std::string::npos);

    snes::DisassemblyLine emit_bra;
    emit_bra.pc = 0x0080A0; emit_bra.opcode = 0x80; emit_bra.length = 2;
    emit_bra.mnemonic = "BRA"; emit_bra.bytes = {0x80, 0x04};
    emit_bra.is_control_flow = true;
    const auto bra_emitted = snes::emit_cpp_basic_block({emit_bra});
    assert(bra_emitted.supported);
    assert(bra_emitted.source.find("return 32934U") != std::string::npos);

    std::vector<snes::DisassemblyLine> emit_block;
    snes::DisassemblyLine emit_lda;
    emit_lda.pc = 0x008000; emit_lda.opcode = 0xA9; emit_lda.length = 2;
    emit_lda.mnemonic = "LDA"; emit_lda.bytes = {0xA9, 0x42};
    emit_block.push_back(emit_lda);
    snes::DisassemblyLine emit_sec;
    emit_sec.pc = 0x008002; emit_sec.opcode = 0x38; emit_sec.length = 1;
    emit_sec.mnemonic = "SEC"; emit_sec.bytes = {0x38};
    emit_block.push_back(emit_sec);
    const auto emitted = snes::emit_cpp_basic_block(emit_block);
    assert(emitted.supported);
    assert(emitted.source.find("translated_block") != std::string::npos);
    assert(emitted.source.find("s.a & 0xFF00") != std::string::npos);
    assert(emitted.source.find("s.p | 0x01") != std::string::npos);
    assert(emitted.source.find("s.p & ~0x82") != std::string::npos);
    auto invalid_block = emit_block;
    invalid_block[1].pc = 0x008004;
    assert(!snes::emit_cpp_basic_block(invalid_block).supported);

    snes::DisassemblyLine emit_ldx;
    emit_ldx.pc = 0x008003; emit_ldx.opcode = 0xA2; emit_ldx.length = 3;
    emit_ldx.mnemonic = "LDX"; emit_ldx.bytes = {0xA2, 0x34, 0x12};
    const auto wide_emitted = snes::emit_cpp_basic_block({emit_ldx});
    assert(wide_emitted.supported);
    assert(wide_emitted.source.find("s.x = static_cast<std::uint16_t>(4660)") != std::string::npos);

    snes::DisassemblyLine emit_lda_absolute;
    emit_lda_absolute.pc = 0x008040; emit_lda_absolute.opcode = 0xAD;
    emit_lda_absolute.length = 3; emit_lda_absolute.mnemonic = "LDA";
    emit_lda_absolute.bytes = {0xAD, 0x00, 0x20};
    const auto absolute_load = snes::emit_cpp_basic_block({emit_lda_absolute});
    assert(absolute_load.supported);
    assert(absolute_load.source.find("snes_read8(s, address)") != std::string::npos);
    assert(absolute_load.source.find("s.dbr") != std::string::npos);

    snes::DisassemblyLine emit_sta_absolute;
    emit_sta_absolute.pc = 0x008050; emit_sta_absolute.opcode = 0x8D;
    emit_sta_absolute.length = 3; emit_sta_absolute.mnemonic = "STA";
    emit_sta_absolute.bytes = {0x8D, 0x00, 0x21};
    const auto absolute_store = snes::emit_cpp_basic_block({emit_sta_absolute});
    assert(absolute_store.supported);
    assert(absolute_store.source.find("snes_write8(s, address") != std::string::npos);
    assert(absolute_store.source.find("s.a >> 8U") != std::string::npos);
    assert(absolute_store.source.find("(address & 0xFF0000U) | ((address + 1U) & 0xFFFFU)") != std::string::npos);

    snes::DisassemblyLine emit_stz_dp;
    emit_stz_dp.pc = 0x008060; emit_stz_dp.opcode = 0x64;
    emit_stz_dp.length = 2; emit_stz_dp.mnemonic = "STZ";
    emit_stz_dp.bytes = {0x64, 0xFF};
    const auto stz_dp = snes::emit_cpp_basic_block({emit_stz_dp});
    assert(stz_dp.supported);
    assert(stz_dp.source.find("(s.p & 32U) == 0") != std::string::npos);

    snes::DisassemblyLine emit_stz_abs;
    emit_stz_abs.pc = 0x008070; emit_stz_abs.opcode = 0x9C;
    emit_stz_abs.length = 3; emit_stz_abs.mnemonic = "STZ";
    emit_stz_abs.bytes = {0x9C, 0xFF, 0xFF};
    const auto stz_abs = snes::emit_cpp_basic_block({emit_stz_abs});
    assert(stz_abs.supported);
    assert(stz_abs.source.find("(address & 0xFF0000U) | ((address + 1U) & 0xFFFFU)") != std::string::npos);

    snes::DisassemblyLine emit_stx_abs;
    emit_stx_abs.pc = 0x008080; emit_stx_abs.opcode = 0x8E;
    emit_stx_abs.length = 3; emit_stx_abs.mnemonic = "STX";
    emit_stx_abs.bytes = {0x8E, 0x00, 0x20};
    const auto stx_abs = snes::emit_cpp_basic_block({emit_stx_abs});
    assert(stx_abs.supported);
    assert(stx_abs.source.find("s.x >> 8U") != std::string::npos);

}
