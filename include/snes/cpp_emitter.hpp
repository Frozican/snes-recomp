#pragma once

#include "snes/disassembler.hpp"

#include <string>
#include <vector>

namespace snes {

struct CppEmission {
    bool supported{};
    std::string source;
    std::vector<std::string> diagnostics;
};

// Emits a deliberately small, straight-line 65C816 subset as native C++.
// Control flow, memory accesses, and unsupported opcodes are rejected.
[[nodiscard]] CppEmission emit_cpp_basic_block(
    const std::vector<DisassemblyLine>& instructions);

} // namespace snes
