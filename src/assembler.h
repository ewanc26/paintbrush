#pragma once
#include <string>

#include "image.h"
#include "source_map.h"

namespace pb {

struct PaintOptions {
    uint32_t cells = 64;             // smallest canvas side, in cells
    const Image* picture = nullptr;  // paint with this instead of a dream
    uint64_t seed = 0;               // varies the dream; 0 leaves it to the program
    int layout = -1;                 // index into kLayoutNames; negative lets it choose
};

// Paintbrush text (.pbt) to canvas, and back.
Image assemble(const std::string& source, const std::string& path, const PaintOptions& options = {},
               SourceMap* map = nullptr);
std::string disassemble(const Image& image, const std::string& path);

}  // namespace pb
