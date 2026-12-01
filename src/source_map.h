#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace pb {

// What a .pbt source knows that its painting forgets.
struct SourceMap {
    std::vector<int> lines;               // source line of each cell
    std::map<uint32_t, std::string> names;  // pattern to $name
};

}  // namespace pb
