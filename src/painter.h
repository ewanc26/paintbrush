#pragma once
#include <cstdint>

#include "image.h"

namespace pb {

// The ways a dream may be arranged, grouped by theme. A scene never borrows
// components from another theme.
inline constexpr const char* kLayoutNames[] = {
    // surreal
    "plain", "lake", "isles", "triptych",
    // pagan and Celtic
    "henge", "wheel", "passage", "grove",
    // countryside
    "mountains", "desert", "ocean", "forest", "cosmos", "city",
    // blocky
    "overworld", "mineshaft", "netherworld", "voidlands",
    // deep sea
    "reef", "wreck", "trench", "kelp",
    // frozen north
    "aurora", "blizzard", "frozen", "drift", "pack",
    // gothic
    "cathedral", "gargoyles", "crypt", "vigil", "howl"};

// A scene determined entirely by the seed. A
// negative layout lets the seed choose (among the first eighteen names); otherwise
// it indexes kLayoutNames.
Image dream(uint32_t side, uint64_t seed, int layout = -1);

}  // namespace pb
