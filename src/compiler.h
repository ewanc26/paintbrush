#pragma once
#include <string>
#include <vector>

#include "image.h"
#include "source_map.h"

namespace pb {

struct Program {
    std::string c_source;
    std::vector<std::string> link_sources;  // FFI .c files, relative to the image
};

// A source map, when the canvas came from text, makes messages cite its lines
// and names.
Program compile(const Image& image, const std::string& path, const SourceMap* map = nullptr);

// Rewrites a C compiler's complaints about generated code in Paintbrush terms.
std::string translate_diagnostics(const std::string& output, const std::string& path, size_t cells_wide,
                                  const SourceMap* map = nullptr);

}  // namespace pb
