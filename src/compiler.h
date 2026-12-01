#pragma once
#include <cstdint>
#include <functional>
#include <set>
#include <string>
#include <vector>

#include "image.h"
#include "source_map.h"

namespace pb {

// The declarations and definitions one canvas contributes to a translation unit.
struct Fragments {
    std::string includes, types, prototypes, globals, functions;
    std::vector<std::string> links;  // FFI .c files, as paths
    std::set<uint32_t> declared;     // names this canvas and its imports declare
    bool has_main = false;
};

// Loads a canvas named by an import, relative to the importing path. A module
// that has already been loaded yields nothing, so each is compiled once.
using Loader = std::function<Fragments(const std::string& from, const std::string& target)>;

struct Program {
    std::string c_source;
    std::vector<std::string> link_sources;  // FFI .c files, relative to the image
};

// A source map, when the canvas came from text, makes messages cite its lines
// and names. The loader resolves import instructions.
Program compile(const Image& image, const std::string& path, const SourceMap* map = nullptr,
                const Loader& loader = nullptr);

// An imported canvas: its parts, without a main or the runtime.
Fragments compile_module(const Image& image, const std::string& path, const SourceMap* map,
                         const Loader& loader);

// Rewrites a C compiler's complaints about generated code in Paintbrush terms.
std::string translate_diagnostics(const std::string& output, const std::string& path, size_t cells_wide,
                                  const SourceMap* map = nullptr);

}  // namespace pb
