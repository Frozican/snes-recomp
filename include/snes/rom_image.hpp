#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace snes {

class RomImage {
public:
    static RomImage load(const std::filesystem::path& path);
    explicit RomImage(std::vector<std::uint8_t> bytes);

    [[nodiscard]] std::span<const std::uint8_t> bytes() const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] bool has_copier_header() const noexcept;
    [[nodiscard]] std::size_t data_offset() const noexcept;

private:
    std::vector<std::uint8_t> bytes_;
    bool copier_header_{false};
};

} // namespace snes
