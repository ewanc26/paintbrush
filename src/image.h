#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace pb {

// A square image. Pixels are 0xRRGGBB in row-major order; fully transparent
// pixels are read as white.
struct Image {
    uint32_t side = 0;
    std::vector<uint32_t> pixels;
};

Image read_png(const std::string& path);
void write_png(const std::string& path, const Image& image);

}  // namespace pb
