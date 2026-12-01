#include "canvas.h"

#include <algorithm>
#include <array>
#include <bitset>
#include <cstdlib>
#include <stdexcept>
#include <utility>

#include "opcodes.h"

namespace pb {
namespace {

// Names keep this far from every instruction, so a slip of the brush on an
// instruction is reported instead of quietly becoming a name.
constexpr unsigned kClearance = 3;
// The two colours of a painted cell differ by at least this much in one channel.
constexpr int kContrast = 26;

}  // namespace

unsigned pattern_distance(uint32_t a, uint32_t b) {
    const unsigned differ = unsigned(std::bitset<24>(a ^ b).count());
    return std::min(differ, 25 - differ);
}

const char* near_instruction(uint32_t pattern) {
    for (const auto& info : kOps)
        if (pattern_distance(info.pattern, pattern) < kClearance) return info.mnemonic;
    return nullptr;
}

Canvas::Canvas(const Image& image, std::string path)
    : image_(image), path_(std::move(path)), cells_(image.side / kCell) {
    if (image.side % kCell != 0)
        throw std::runtime_error(path_ + ": the canvas side must be a multiple of 5 pixels, got " +
                                 std::to_string(image.side));
}

void Canvas::fail(size_t index, const std::string& why) const {
    const size_t column = index % cells_, row = index / cells_;
    throw std::runtime_error(path_ + ": cell (" + std::to_string(column) + "," + std::to_string(row) +
                             ") at pixel (" + std::to_string(column * kCell) + "," +
                             std::to_string(row * kCell) + "): " + why);
}

uint32_t Canvas::data(size_t index) const {
    const size_t left = index % cells_ * kCell, top = index / cells_ * kCell;
    const uint32_t first = image_.pixels[top * image_.side + left];
    uint32_t second = first, mask = 0;
    bool two = false;
    for (uint32_t y = 0; y < kCell; ++y) {
        for (uint32_t x = 0; x < kCell; ++x) {
            const uint32_t colour = image_.pixels[(top + y) * image_.side + left + x];
            if (colour == first) continue;
            if (two && colour != second) fail(index, "a cell uses two colours, found more");
            second = colour;
            two = true;
            mask |= 1u << (y * kCell + x);
        }
    }
    // The top-left pixel never differs from itself.
    return mask >> 1;
}

uint32_t Canvas::token(size_t index) const {
    const uint32_t pattern = data(index);
    if (pattern == kNop) return kNop;
    for (const auto& info : kOps)
        if (info.pattern == pattern) return uint32_t(info.op);
    if (const char* near = near_instruction(pattern))
        fail(index, std::string("damaged pattern, close to '") + near + "'");
    return pattern;
}

Image render(const std::vector<uint32_t>& patterns, uint32_t cells, const Image& picture) {
    Image image;
    image.side = cells * kCell;
    image.pixels.resize(size_t(image.side) * image.side);
    for (size_t index = 0; index < patterns.size(); ++index) {
        const uint32_t left = uint32_t(index % cells) * kCell, top = uint32_t(index / cells) * kCell;
        const uint32_t mask = patterns[index] << 1;
        // Each of the two colours is the average of the picture beneath it.
        std::array<std::array<int, 3>, 2> sum{};
        std::array<int, 2> size{};
        for (uint32_t bit = 0; bit < kCell * kCell; ++bit) {
            const uint64_t px = uint64_t(left + bit % kCell) * picture.side / image.side;
            const uint64_t py = uint64_t(top + bit / kCell) * picture.side / image.side;
            const uint32_t colour = picture.pixels[py * picture.side + px];
            const int part = mask >> bit & 1;
            for (int c = 0; c < 3; ++c) sum[part][c] += int(colour >> (16 - 8 * c) & 255);
            ++size[part];
        }
        std::array<std::array<int, 3>, 2> tone{};
        for (int part = 0; part < 2; ++part)
            for (int c = 0; c < 3; ++c)
                tone[part][c] = sum[part][c] / std::max(size[part], 1);
        if (size[1] == 0) tone[1] = tone[0];
        // Push the tones apart where the picture is too flat to show a pattern.
        int widest = 0;
        for (int c = 0; c < 3; ++c) widest = std::max(widest, std::abs(tone[0][c] - tone[1][c]));
        if (widest < kContrast) {
            const int light = tone[0][0] + tone[0][1] + tone[0][2];
            const int direction = light > 382 ? -1 : 1;
            for (int c = 0; c < 3; ++c)
                tone[1][c] = std::clamp(tone[0][c] + direction * kContrast, 0, 255);
        }
        for (uint32_t bit = 0; bit < kCell * kCell; ++bit) {
            const auto& t = tone[mask >> bit & 1];
            image.pixels[size_t(top + bit / kCell) * image.side + left + bit % kCell] =
                uint32_t(t[0]) << 16 | uint32_t(t[1]) << 8 | uint32_t(t[2]);
        }
    }
    return image;
}

}  // namespace pb
