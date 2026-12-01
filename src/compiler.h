#pragma once
#include <string>
#include <vector>

#include "image.h"

namespace pb {

struct Program {
    std::string c_source;
    std::vector<std::string> link_sources;  // FFI .c files, relative to the image
};

Program compile(const Image& image, const std::string& path);

}  // namespace pb
