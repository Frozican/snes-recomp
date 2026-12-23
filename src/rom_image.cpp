#include "snes/rom_image.hpp"

#include <fstream>
#include <stdexcept>
#include <utility>

namespace snes {

RomImage RomImage::load(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Could not open ROM file: " + path.string());
    }

    std::vector<std::uint8_t> bytes;
    char value{};
    while (input.get(value)) {
        bytes.push_back(static_cast<std::uint8_t>(static_cast<unsigned char>(value)));
    }
    if (input.bad()) {
        throw std::runtime_error("Failed while reading ROM file: " + path.string());
    }
    if (bytes.empty()) {
        throw std::runtime_error("ROM file is empty.");
    }
    return RomImage(std::move(bytes));
}

RomImage::RomImage(std::vector<std::uint8_t> bytes) : bytes_(std::move(bytes)) {
    // Common copier-header convention: 512 extra bytes before a 1 KiB-aligned ROM.
    copier_header_ = (bytes_.size() % 1024U) == 512U;
}

std::span<const std::uint8_t> RomImage::bytes() const noexcept {
    return std::span<const std::uint8_t>(bytes_).subspan(data_offset());
}

std::size_t RomImage::size() const noexcept {
    return bytes_.size() - data_offset();
}

bool RomImage::has_copier_header() const noexcept { return copier_header_; }
std::size_t RomImage::data_offset() const noexcept { return copier_header_ ? 512U : 0U; }

} // namespace snes
