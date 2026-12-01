// The layer between pixels and tokens. A canvas is a grid of 5x5 cells that
// touch edge to edge. Only the pattern two colours make within a cell carries
// meaning; the colours themselves are free for painting.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "image.h"

namespace pb {

inline constexpr uint32_t kCell = 5;
inline constexpr uint32_t kMaxCells = 4096 / kCell;

// Pixels differing between two patterns, a pattern and its negative being equal.
unsigned pattern_distance(uint32_t a, uint32_t b);
// The instruction a pattern is too close to for use as a name, or null.
const char* near_instruction(uint32_t pattern);

class Canvas {
public:
    // Throws if the image does not divide into whole cells.
    Canvas(const Image& image, std::string path);

    size_t count() const { return size_t(cells_) * cells_; }
    // The cell read as syntax: an Op, a name, or nop.
    uint32_t token(size_t index) const;
    // The cell read as literal data: its raw 24-bit pattern.
    uint32_t data(size_t index) const;
    [[noreturn]] void fail(size_t index, const std::string& why) const;

private:
    const Image& image_;
    std::string path_;
    uint32_t cells_;
};

// Paints a cells x cells canvas carrying the given patterns (one per cell),
// taking its colours from a square picture of any size.
Image render(const std::vector<uint32_t>& patterns, uint32_t cells, const Image& picture);

}  // namespace pb
