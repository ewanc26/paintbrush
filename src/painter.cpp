// Composes the picture a program is painted with. Nothing here affects what a
// program means.
#include "painter.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <vector>

namespace pb {
namespace {

struct Rng {
    uint64_t state;
    // splitmix64
    uint64_t next() {
        uint64_t z = (state += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    double between(double low, double high) { return low + (high - low) * double(next() >> 11) * 0x1p-53; }
};

struct Colour {
    double r, g, b;
};

Colour hex(uint32_t v) { return {double(v >> 16 & 255), double(v >> 8 & 255), double(v & 255)}; }

Colour mix(Colour a, Colour b, double t) {
    t = std::clamp(t, 0.0, 1.0);
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}

// zenith, middle sky, horizon, ground dark, ground light, accent, bright
using Palette = std::array<uint32_t, 7>;
constexpr Palette kPalettes[] = {
    {0x14123A, 0x6B2D78, 0xF08A5D, 0x2A1B3D, 0xB8586A, 0x3EC1C9, 0xFFF0C9},
    {0x03303A, 0x0F7C7C, 0xF2D388, 0x3B1F2B, 0xC98474, 0xE4455E, 0xF9F5E3},
    {0x1B0A2A, 0x9B1D64, 0xF7B32B, 0x0B3C49, 0x4E937A, 0xF45866, 0xF7F7FF},
    {0x0C1446, 0x2B7A9B, 0xCDEDEA, 0x5B2A18, 0xE09F3E, 0x9E2A2B, 0xFFF3B0},
    {0x2D1E2F, 0x44AF69, 0xFCD5CE, 0x22223B, 0x9A8C98, 0xF8333C, 0xFCFCFC},
    {0x10002B, 0x5A189A, 0xFF9E9E, 0x004B23, 0x70E000, 0xFFBA08, 0xE0FBFC},
};

struct Segment {
    double ax, ay, bx, by, width;
};

// Whether a point lies on a stroke that narrows towards its tip.
bool on(const Segment& s, double x, double y) {
    const double dx = s.bx - s.ax, dy = s.by - s.ay;
    const double t = std::clamp(((x - s.ax) * dx + (y - s.ay) * dy) / (dx * dx + dy * dy), 0.0, 1.0);
    return std::hypot(x - s.ax - t * dx, y - s.ay - t * dy) < s.width * (1 - 0.3 * t);
}

// A forking limb, used for both branches and antlers.
void grow(std::vector<Segment>& out, double x, double y, double angle, double length, double width,
          double spread, int depth) {
    const double ex = x + std::cos(angle) * length, ey = y + std::sin(angle) * length;
    out.push_back({x, y, ex, ey, width});
    if (depth == 0) return;
    for (const double turn : {-spread, spread * 0.8})
        grow(out, ex, ey, angle + turn, length * 0.76, width * 0.72, spread, depth - 1);
}

// In the order of kLayoutNames: each theme's layouts stand together.
enum Layout {
    kPlain, kLake, kIsles, kTriptych,                      // surreal
    kHenge, kWheel, kPassage, kGrove,                      // pagan
    kMountains, kDesert, kOcean, kForest, kCosmos, kCity,  // country
    kOverworld, kMineshaft, kNetherworld, kVoidlands,      // blocky
    kReef, kWreck, kTrench, kKelp,                         // deep sea
    kAurora, kBlizzard, kFrozen, kDrift, kPack,            // frozen north
    kCathedral, kGargoyles, kCrypt, kVigil, kHowl          // gothic
};

// Seeds choose among the first eighteen layouts only, so every seeded painting
// made before the newer themes is unchanged. The newer layouts need --layout.
constexpr int kSeeded = 18;

// Palettes for the newer themes: two each, chosen by the seed. Index 0 is the
// zenith, 1 the middle, 2 the horizon, 3 the darkest, 4 the mid-tone, 5 the accent,
// 6 the brightest. Each theme has its own palettes and never shares them.
constexpr Palette kThemeInks[3][2] = {
    {{0x0B3D5C, 0x06223F, 0x020B1C, 0x0C3B3A, 0x2FB8AC, 0xF5A25D, 0xD7F9FF},   // deep sea
     {0x1A1F4A, 0x0D3B66, 0x041427, 0x1B4D3E, 0x7BE0D6, 0xFF7F50, 0xE7FFF9}},
    {{0x0A1B3A, 0x2A5B8C, 0xBFE3F2, 0xDDEFF7, 0x8EC5E0, 0x7CFFC4, 0xFFFFFF},   // frozen north
     {0x14144A, 0x3E2F78, 0xB7C9F2, 0xE9F1FF, 0x6F8FD6, 0xB4FFE3, 0xFFFFFF}},
    {{0x0B0812, 0x2B2233, 0x4B3850, 0x1A1420, 0x8A2B3F, 0xE8B04B, 0xFFE9B0},   // gothic
     {0x0E0A14, 0x3A2A48, 0x5E4A6E, 0x1F1828, 0x2E6B5E, 0xF0C36A, 0xFFF3D1}},
};

constexpr double kTau = 6.283185307179586;

struct Drip {
    double x, length, width;
};
struct Orb {
    double x, y, r;
};
// Where a standing stone rises, its half width and height.
struct Stone {
    double x, base, w, h;
};

// A repeatable value from 0 to 1 for a point on an integer grid.
double chance(int i, int j, uint64_t salt) {
    Rng rng{salt ^ (uint64_t(uint32_t(i)) << 32 | uint32_t(j))};
    return double(rng.next() >> 11) * 0x1p-53;
}

// Smooth noise along a line, for ridges and ragged edges.
double ridge_noise(double at, uint64_t salt) {
    const int i = int(std::floor(at));
    const double t = at - i, s = t * t * (3 - 2 * t);
    return chance(i, 0, salt) * (1 - s) + chance(i + 1, 0, salt) * s;
}

// Blocky worlds are built from cubes a sixteenth of the canvas across, each
// textured with sixty-fourths.
constexpr double kBlock = 1.0 / 16;

struct Cube {
    int i, j;     // which block
    double u, v;  // position within it
    double grain;
};

Cube cube_at(double x, double y, uint64_t salt) {
    const int i = int(std::floor(x / kBlock)), j = int(std::floor(y / kBlock));
    return {i, j, x / kBlock - i, y / kBlock - j,
            chance(int(std::floor(x * 64)), int(std::floor(y * 64)), salt)};
}

// A block's surface: speckled, lit along the top and shaded along the bottom.
Colour textured(const Cube& b, Colour base) {
    Colour c = mix(base, {0, 0, 0}, b.grain * 0.28);
    if (b.v < 0.25) c = mix(c, {255, 255, 255}, 0.14);
    if (b.v > 0.75 || b.u > 0.75) c = mix(c, {0, 0, 0}, 0.2);
    return c;
}

// One dream: the motifs, and the layouts that arrange them. Every motif paints
// over the colour it is given.
class Scene {
public:
    Scene(uint64_t seed, int wanted) : rng{seed}, salt(seed) {
        const Palette& p = kPalettes[rng.next() % std::size(kPalettes)];
        zenith = hex(p[0]), middle = hex(p[1]), low = hex(p[2]), dark = hex(p[3]);
        pale = hex(p[4]), accent = hex(p[5]), bright = hex(p[6]);

        const int drawn = int(rng.next() % kSeeded);
        layout = wanted < 0 ? drawn : wanted;
        horizon = layout == kLake ? rng.between(0.54, 0.6) : rng.between(0.52, 0.66);
        swirl = rng.between(5, 11), phase = rng.between(0, kTau);
        centre_x = rng.between(0.25, 0.75), centre_y = rng.between(0.18, 0.3);
        centre_r = rng.between(0.13, 0.2), gaze = rng.between(-0.35, 0.35);
        faces_left = centre_x > 0.5;
        if (layout == kGrove) centre_x = 0.5, centre_y = 0.3, centre_r = 0.15;
        if (layout == kIsles) centre_x = faces_left ? 0.68 : 0.32, centre_y = 0.27;
        door_x = faces_left ? rng.between(0.14, 0.26) : rng.between(0.74, 0.86);
        door_w = rng.between(0.07, 0.1), door_h = rng.between(0.24, 0.32);
        door_base = horizon + rng.between(0.17, 0.26);
        stair_x = faces_left ? rng.between(0.6, 0.7) : rng.between(0.12, 0.22);

        // What hangs in the sky. Dreams have a weeping eye, a melting clock or a
        // drifting fish; sacred places a triskele, the triple moon or an antlered
        // god. Other themes have nothing of the kind.
        subject = int(rng.next() % 3) + (layout >= kHenge ? 3 : 0);
        has_stairs = rng.next() % 3 != 0;
        has_door = !has_stairs || rng.next() % 4 != 0;
        has_knotwork = rng.next() % 3 != 0;
        hour = rng.between(0, kTau), minute = rng.between(0, kTau);

        for (int i = 0; i < 5; ++i)
            drips.push_back({rng.between(-0.85, 0.85), rng.between(0.35, 1.8), rng.between(0.05, 0.13)});
        for (int i = 0; i < 4; ++i)
            orbs.push_back({rng.between(0.08, 0.92), rng.between(0.3, horizon - 0.04),
                            rng.between(0.025, 0.065)});

        // Branches above, and their reflection as roots.
        tree.push_back({0, -0.03, 0, 0.05, 0.022});
        for (const double lean : {-0.75, 0.0, 0.75}) {
            grow(tree, 0, -0.02, -1.5708 + lean, 0.058, 0.013, 0.55, 2);
            grow(tree, 0, 0.04, 1.5708 + lean, 0.048, 0.012, 0.6, 2);
        }
        // Antlers, in the same units as the head they crown.
        for (const double side_of : {-1.0, 1.0})
            grow(antlers, side_of * 0.28, -0.3, -1.5708 + side_of * 0.75, 0.55, 0.12, 0.62, 2);
        // Two great trunks whose boughs meet overhead.
        for (const double side_of : {-1.0, 1.0}) {
            const double x = 0.5 + side_of * 0.43;
            grove.push_back({x + side_of * 0.03, 1.02, x, 0.46, 0.055});
            for (const double lean : {-0.35, 0.3, 1.05})
                grow(grove, x, 0.48, -1.5708 - side_of * lean, 0.145, 0.024, 0.42, 3);
        }

        const double circle_x = faces_left ? rng.between(0.62, 0.74) : rng.between(0.26, 0.38);
        for (int i = 0; i < 5; ++i) {
            const double around = i * 1.2566 + 0.3;
            stones.push_back({circle_x + 0.23 * std::cos(around), horizon + 0.11 + 0.07 * std::sin(around),
                              rng.between(0.028, 0.04), rng.between(0.13, 0.2)});
        }
        std::sort(stones.begin(), stones.end(),
                  [](const Stone& a, const Stone& b) { return a.base < b.base; });

        // The newer themes draw no random numbers from rng, so the seeded
        // scenes above are untouched. Their details come from salt instead.
        if (layout >= kReef) {
            const int theme = layout >= kCathedral ? 2 : layout >= kAurora ? 1 : 0;
            ink = kThemeInks[theme][chance(0, 0, salt) < 0.5 ? 0 : 1];
            for (const double at : {0.12, 0.34, 0.6, 0.84})
                grow(coral, at, 1.0, -1.5708 + 0.5 * (at - 0.5), 0.2, 0.018, 0.5, 3);
            for (int i = 0; i < 4; ++i) {
                const double ox = 0.2 + 0.6 * chance(i, 0, salt ^ 0xC2);
                const double oy = 0.62 + 0.3 * chance(i, 1, salt ^ 0xC2);
                for (int k = 0; k < 6; ++k)
                    grow(cracks, ox, oy, k * kTau / 6 + 0.4 * chance(k, i, salt ^ 0x3F), 0.16, 0.003, 0.45, 2);
            }
        }
    }

    Colour shade(double x, double y) const {
        switch (layout) {
            case kLake: return lake(x, y);
            case kHenge: return henge(x, y);
            case kWheel: return wheel(x, y);
            case kPassage: return passage(x, y);
            case kGrove: return sacred_grove(x, y);
            case kIsles: return isles(x, y);
            case kTriptych: return triptych(x, y);
            case kMountains: return mountains(x, y);
            case kDesert: return desert(x, y);
            case kOcean: return ocean(x, y);
            case kForest: return forest(x, y);
            case kCosmos: return cosmos(x, y);
            case kCity: return city(x, y);
            case kOverworld: return overworld(x, y);
            case kMineshaft: return mineshaft(x, y);
            case kNetherworld: return netherworld(x, y);
            case kVoidlands: return voidlands(x, y);
            case kReef: return reef(x, y);
            case kWreck: return wreck(x, y);
            case kTrench: return trench(x, y);
            case kKelp: return kelp(x, y);
            case kAurora: return aurora(x, y);
            case kBlizzard: return blizzard(x, y);
            case kFrozen: return frozen(x, y);
            case kDrift: return drift(x, y);
            case kCathedral: return cathedral(x, y);
            case kGargoyles: return gargoyles(x, y);
            case kCrypt: return crypt(x, y);
            case kVigil: return vigil(x, y);
            case kPack: return pack(x, y);
            case kHowl: return howl(x, y);
            default: return plain(x, y);
        }
    }

private:
    // ---- layouts ---------------------------------------------------------

    // A chequered plain under a hanging apparition.
    Colour plain(double x, double y) const {
        Colour c = land(x, y);
        for (const Orb& o : orbs) orb(c, x, y, o, true);
        apparition(c, x, y, centre_x, centre_y, centre_r, subject, true);
        if (has_stairs) stairs(c, x, y, stair_x, 0.97);
        if (has_door) door(c, x, y, door_x, door_base, door_w, door_h);
        return c;
    }

    // Still water that remembers the sky, with a moon that was never above it.
    Colour lake(double x, double y) const {
        const auto above = [&](double px, double py) {
            Colour c = land(px, py);
            for (const Orb& o : orbs) orb(c, px, py, o, false);
            apparition(c, px, py, centre_x, centre_y, centre_r, subject, false);
            return c;
        };
        Colour c;
        if (y < horizon + 0.012) {
            c = above(x, y);
        } else {
            const double depth = y - horizon;
            const double ripple = 0.035 * depth * std::sin(y * 120 + phase) + 0.012 * std::sin(y * 43 + x * 9);
            c = mix(above(x + ripple, std::max(0.0, horizon - depth * 1.15)), zenith, 0.18 + depth * 0.7);
            if (std::sin(y * 190 + 4 * std::sin(x * 13)) > 0.9) c = mix(c, bright, 0.35);
            const double drowned = std::hypot(x - (1 - centre_x), (y - 0.85) * 1.7);
            if (drowned < 0.1) c = mix(c, bright, 0.8);
            // Rings spread from where the door stands on the water.
            const double ring = std::hypot(x - door_x, (y - door_base) * 4);
            if (ring < 0.28 && std::sin(ring * 95) > 0.65) c = mix(c, bright, 0.5);
        }
        door(c, x, y, door_x, door_base, door_w, door_h);
        return c;
    }

    // ---- sacred places ---------------------------------------------------

    // A ring of carved stones on a meadow, beside the tree of life.
    Colour henge(double x, double y) const {
        Colour c = meadow(x, y);
        apparition(c, x, y, centre_x, centre_y, centre_r, subject, false);
        for (const Stone& s : stones) stone(c, x, y, s);
        life_tree(c, x, y, door_x, door_base - 0.12, 1);
        if (has_knotwork) knotwork(c, x, y);
        return c;
    }

    // The wheel of the year, turning about the apparition.
    Colour wheel(double x, double y) const {
        const double dx = x - 0.5, dy = y - 0.5, r = std::hypot(dx, dy);
        const double angle = std::atan2(dy, dx) + gaze;
        Colour c = mix(low, zenith, r * 1.6);
        if (std::sin(angle * 8 + r * 34 + phase) > 0.2) c = mix(c, middle, 0.7);
        if (r < 0.47) {
            // Eight seasons, each in its own field.
            const int season = int(std::floor((angle + kTau) / (kTau / 8))) % 8;
            c = mix(season % 2 ? dark : middle, zenith, (0.47 - r) * 1.2);
            if (std::abs(std::sin(angle * 4)) * r < 0.012) c = bright;
        }
        for (const double rim : {0.47, 0.245})
            if (std::abs(r - rim) < 0.018) c = std::sin(angle * 40) > 0 ? accent : bright;
        // The moon through its eight phases.
        for (int i = 0; i < 8; ++i) {
            const double at = (i + 0.5) * kTau / 8 - gaze;
            const double mx = (dx - 0.36 * std::cos(at)) / 0.062, my = (dy - 0.36 * std::sin(at)) / 0.062;
            const double m = std::hypot(mx, my);
            if (m < 1.2) c = zenith;
            if (m < 1) {
                const double edge = std::cos(i * kTau / 8) * std::sqrt(std::max(0.0, 1 - my * my));
                const bool lit = i <= 4 ? mx > edge : mx < -edge;
                c = lit ? bright : dark;
            }
        }
        if (r < 0.227) c = mix(low, middle, r * 4);
        apparition(c, x, y, 0.5, 0.5, subject == 5 ? 0.13 : 0.16, subject, false);
        // Four trees guard the corners.
        for (const double tx : {0.12, 0.88})
            for (const double ty : {0.12, 0.88}) life_tree(c, x, y, tx, ty, 0.62);
        return c;
    }

    // Down the throat of a barrow, towards another sky.
    Colour passage(double x, double y) const {
        const double dx = x - 0.5, dy = y - 0.46;
        // Distance from the axis, measured so that equal values trace an arch.
        const double arch = dy < 0 ? std::hypot(dx, dy) : std::max(std::abs(dx), dy * 0.92);
        if (arch < 0.2) {
            Colour c = sky(x, y);
            if (y > 0.54) c = mix(dark, low, (0.66 - y) * 6);
            apparition(c, x, y, 0.5, 0.4, subject == 5 || subject == 4 ? 0.085 : 0.11, subject, false);
            stone(c, x, y, {0.41, 0.62, 0.022, 0.1});
            stone(c, x, y, {0.59, 0.62, 0.022, 0.1});
            return c;
        }
        const double depth = std::log(arch / 0.2) / std::log(1.42);
        const int ring = int(depth);
        const double within = depth - ring;
        const double angle = std::atan2(dy, dx);
        const bool floor = dy > 0 && dy * 0.92 >= std::abs(dx);
        Colour c = mix({196, 186, 172}, ring % 2 ? middle : dark, 0.55);
        if (floor) c = mix(((int(std::floor(dx / dy * 3.5)) + ring) & 1) ? dark : pale, zenith, 0.15);
        c = mix(c, zenith, 0.55 - depth * 0.16);
        const double joint = std::fmod(angle * 3.2 + ring * 0.5 + 20, 1.0);
        if (within < 0.13 || (!floor && joint < 0.09)) c = zenith;
        // Spirals pecked into every other course.
        if (!floor && ring % 2 == 1) {
            const double sx = joint - 0.55, sy = within - 0.55, s = std::hypot(sx, sy);
            if (s < 0.4 && std::cos(std::atan2(sy, sx) + s * 22) > 0.45) c = mix(c, bright, 0.75);
        }
        if (within > 0.9) c = mix(c, accent, 0.45);
        return c;
    }

    // Two old trees close over a clearing.
    Colour sacred_grove(double x, double y) const {
        Colour c = meadow(x, y);
        for (const Stone& s : stones) stone(c, x, y, {0.5 + (s.x - 0.5) * 0.45, s.base, s.w, s.h});
        for (const Segment& limb : grove) {
            if (on({limb.ax, limb.ay, limb.bx, limb.by, limb.width + 0.012}, x, y)) c = zenith;
            if (on(limb, x, y)) {
                c = mix(dark, zenith, 0.35);
                if (std::sin(x * 120 + 6 * std::sin(y * 31)) > 0.65) c = mix(c, pale, 0.45);
            }
        }
        // A canopy of leaves along the top, with the visitor hanging beneath.
        const double canopy = 0.06 + 0.04 * std::sin(x * 21 + phase) + 0.12 * std::abs(x - 0.5);
        if (y < canopy) c = std::sin(x * 97 + y * 41) * std::sin(y * 89 - x * 23) > 0.15 ? pale : dark;
        apparition(c, x, y, centre_x, centre_y + 0.03, centre_r, subject, true);
        if (has_knotwork) knotwork(c, x, y);
        return c;
    }

    // Pieces of the land, adrift, each keeping one thing.
    Colour isles(double x, double y) const {
        Colour c = sky(x, y * horizon);
        if (std::sin(x * 163 + phase) * std::sin(y * 131) > 0.93) c = bright;
        for (const Orb& o : orbs) orb(c, x, y, o, false);
        apparition(c, x, y, centre_x, centre_y, centre_r, subject, true);
        const double side_of = faces_left ? 1 : -1;
        const auto at = [&](double u) { return 0.5 - side_of * u; };
        island(c, x, y, at(0.2), 0.7, 0.18);
        island(c, x, y, at(-0.25), 0.82, 0.25);
        island(c, x, y, at(0.32), 0.38, 0.11);
        door(c, x, y, at(0.2), 0.7, 0.06, 0.15);
        door(c, x, y, at(-0.34), 0.82, 0.045, 0.1);
        orb(c, x, y, {at(0.32), 0.31, 0.065}, false);
        orb(c, x, y, {at(-0.15), 0.775, 0.045}, false);
        stairs(c, x, y, at(0.0) - 0.12, 0.97);
        return c;
    }

    // Three arched windows, three visitations.
    Colour triptych(double x, double y) const {
        const int panel = std::min(2, int(x * 3));
        const double px = x * 3 - panel - 0.5;  // -0.5 to 0.5 across a panel
        const double top = panel == 1 ? 0.2 : 0.3;
        const double reach = std::hypot(px, std::min(0.0, y - top) * 3);
        Colour c = zenith;
        if (std::sin((x + y) * 70) * std::sin((x - y) * 70) > 0.35) c = mix(zenith, accent, 0.55);
        if (reach < 0.47 && y < 0.93) c = bright;
        if (reach < 0.4 && y < 0.905) {
            c = sky(x, std::max(0.0, y - (panel == 1 ? 0.0 : 0.1)));
            if (y > 0.68) {
                const double depth = 0.11 / (y - 0.668);
                const bool odd = (int(std::floor(px * depth * 8)) + int(std::floor(depth * 9))) & 1;
                c = mix(odd ? dark : pale, low, 0.8 - (y - 0.68) * 6);
            }
            const int shown = (subject + panel + 2) % 3;
            const double size = shown == 2 ? 0.125 : 0.115;
            const double cx = (panel + 0.5) / 3, cy = panel == 1 ? 0.31 : 0.42;
            apparition(c, x, y, cx, cy, size, shown, true);
            if (panel == 1)
                stairs(c, x, y, cx - 0.1, 0.88);
            else
                door(c, x, y, cx, 0.84, 0.045, 0.14);
        }
        return c;
    }

    // ---- wider country ---------------------------------------------------

    // Range upon range, each paler than the one in front.
    Colour mountains(double x, double y) const {
        Colour c = sky(x, y * 0.9);
        disc(c, x, y, centre_x, centre_y, 0.075);
        birds(c, x, y, 1 - centre_x, 0.17);
        for (int range = 0; range < 4; ++range) {
            const double peak = ridge_noise(x * (3 + range) + range * 7, salt);
            const double top = 0.36 + range * 0.14 + (0.5 - peak) * 0.3 +
                               (ridge_noise(x * 17, salt + range) - 0.5) * 0.04;
            if (y < top) continue;
            c = mix(mix(middle, zenith, range / 3.0), low, 0.55 - (y - top) * 2.4);
            const double snow = 0.035 + 0.03 * ridge_noise(x * 31, salt + 9);
            if (range < 2 && y - top < snow && peak > 0.45) c = mix(bright, middle, (y - top) / snow * 0.4);
        }
        // Firs along the nearest slope.
        for (int n = 0; n < 9; ++n)
            fir(c, x, y, (n + chance(n, 11, salt)) / 9, 1.0, 0.07 + 0.09 * chance(n, 12, salt));
        return c;
    }

    // Dunes, pyramids and a sun far too large.
    Colour desert(double x, double y) const {
        Colour c = sky(x, y);
        const double sun = std::hypot(x - (1 - centre_x), y - horizon + 0.06);
        if (sun < 0.24) c = std::fmod(y * 28, 1.0) < 0.2 && y > horizon - 0.14 ? c : mix(bright, accent, sun * 3.6);
        birds(c, x, y, centre_x, centre_y);
        for (const double at : {door_x - 0.05, door_x + 0.14}) {
            const double height = at < door_x ? 0.24 : 0.14, dx = x - at;
            if (y < horizon + 0.02 && y > horizon - height + std::abs(dx) * 1.1)
                c = mix(dx < 0 ? pale : dark, low, std::fmod(y * 40, 1.0) < 0.18 ? 0.5 : 0.1);
        }
        for (int dune = 0; dune < 4; ++dune) {
            const double wave = std::sin(x * (4 + dune * 1.7) + phase + dune * 2.3);
            const double top = horizon + dune * 0.11 - 0.035 * wave;
            if (y < top) continue;
            c = mix(mix(low, pale, 0.4 + dune * 0.2), dark, (y - top) * 5 + (wave > 0.3 ? 0.35 : 0));
            if (std::sin((y - top) * 260 + x * 30 + 3 * wave) > 0.85) c = mix(c, bright, 0.25);
        }
        cactus(c, x, y, stair_x + 0.05, 0.95, 0.24);
        cactus(c, x, y, door_x, 0.82, 0.13);
        return c;
    }

    // Open sea, with a small boat that does not seem worried.
    Colour ocean(double x, double y) const {
        Colour c = sky(x, y);
        disc(c, x, y, centre_x, horizon - 0.13, 0.085);
        birds(c, x, y, 1 - centre_x, 0.22);
        if (y > horizon) {
            const double depth = y - horizon;
            const double swell = std::sin(x * (60 - depth * 90) + std::sin(y * 37 + phase) * 3 + y * 190 * (1 - depth));
            c = mix(mix(middle, zenith, depth * 2.4), swell > 0 ? low : dark, 0.22 + depth * 0.3);
            if (swell > 0.75 && std::abs(x - centre_x) < 0.05 + depth * 0.5) c = bright;
        }
        // Great waves roll across the foreground.
        for (int wave = 0; wave < 3; ++wave) {
            const double top = 0.79 + wave * 0.075 - 0.035 * std::abs(std::sin(x * (9 - wave * 2) + wave * 1.9 + phase));
            if (y > top) c = y - top < 0.016 ? bright : mix(accent, zenith, 0.35 + wave * 0.2 + (y - top) * 3);
        }
        const double bx = x - door_x, by = y - (horizon + 0.12);
        if (by > 0 && by < 0.05 && std::abs(bx) < 0.12 - by) c = dark;
        if (std::abs(bx) < 0.008 && by > -0.2 && by <= 0) c = zenith;
        if (by < -0.02 && by > -0.19 && bx > 0.012 && bx < (by + 0.2) * 0.55) c = bright;
        if (by < -0.05 && by > -0.17 && bx < -0.012 && bx > -(by + 0.17) * 0.55) c = accent;
        return c;
    }

    // Deep among the firs, where the lights are.
    Colour forest(double x, double y) const {
        Colour c = sky(x, y * 0.85);
        disc(c, x, y, centre_x, centre_y, 0.1);
        for (int row = 0; row < 4; ++row) {
            const double spacing = 0.09 + row * 0.04, base = 0.58 + row * 0.15;
            const double shifted = x / spacing + chance(row, 1, salt);
            const int tree_index = int(std::floor(shifted));
            const double u = std::abs(shifted - tree_index - 0.5) * spacing;
            const double height = 0.15 + row * 0.07 + 0.1 * chance(tree_index, row, salt);
            // The nearest rows part to leave a path.
            if (row >= 2 && std::abs(x - 0.5) < 0.06 + (row - 2) * 0.1) continue;
            const double up = (base - y) / height;
            const double tier = std::fmod(std::max(up, 0.0) * 4, 1.0);
            const bool needles = up >= 0 && up < 1 && u < spacing * 0.62 * (1 - up) * (1.25 - tier * 0.55);
            if (needles || y > base)
                c = mix(mix(middle, zenith, 0.3 + row * 0.22), dark, y > base ? 0.5 : tier * 0.5);
        }
        if (y > 0.62 && std::abs(x - 0.5 - 0.05 * std::sin(y * 19)) < (y - 0.62) * 0.28)
            c = mix(pale, low, std::sin(y * 90) > 0.4 ? 0.6 : 0.2);
        const int fx = int(x * 40), fy = int(y * 40);
        if (y > 0.4 && chance(fx, fy, salt + 3) > 0.985) c = bright;
        return c;
    }

    // Between worlds.
    Colour cosmos(double x, double y) const {
        const double cloud = ridge_noise(x * 5 + 2 * std::sin(y * 6), salt) * ridge_noise(y * 7 + x * 3, salt + 1);
        Colour c = mix({6, 4, 18}, middle, cloud * 1.3);
        c = mix(c, accent, ridge_noise((x + y) * 6, salt + 2) * cloud);
        const double star = chance(int(x * 64), int(y * 64), salt);
        if (star > 0.975) c = mix(c, bright, (star - 0.975) * 40);
        // A banded planet and its rings.
        const double px = (x - (1 - centre_x)) / 0.24, py = (y - 0.72) / 0.24, r = std::hypot(px, py);
        if (r < 1) c = mix(std::sin(py * 11 + std::sin(px * 4 + phase) * 2) > 0 ? pale : low, zenith, std::hypot(px + 0.5, py + 0.5) * 0.55);
        const double ring = std::hypot(px * 0.58 + py * 0.2, py * 2.2 - px * 0.55);
        if (ring > 0.8 && ring < 1.05 && (py > px * 0.25 || r > 1)) c = ring < 0.9 ? accent : bright;
        for (const Orb& o : orbs) orb(c, x, y, {o.x, o.y * 1.4, o.r * 0.7}, false);
        // A comet and its tail.
        const double along = (x - centre_x) * 0.9 + (centre_y - y) * 0.44;
        const double off = std::abs((x - centre_x) * 0.44 - (centre_y - y) * 0.9);
        if (along < 0 && along > -0.38 && off < 0.026 * (1 + along / 0.38)) c = mix(bright, c, -along / 0.38);
        if (std::hypot(x - centre_x, y - centre_y) < 0.034) c = bright;
        return c;
    }

    // A town of lit windows that nobody lights.
    Colour city(double x, double y) const {
        Colour c = sky(x, y);
        disc(c, x, y, centre_x, centre_y, 0.09);
        for (int row = 0; row < 3; ++row) {
            const double width = 0.085 + row * 0.025;
            const double lean = (row - 1) * 0.07 * (y - 0.8);
            const double shifted = (x + lean) / width + chance(row, 2, salt);
            const int block = int(std::floor(shifted));
            const double u = shifted - block;
            const double top = 0.4 + row * 0.15 + 0.22 * (chance(block, row, salt) - 0.5);
            const bool spire = u > 0.46 && u < 0.54 && y > top - 0.07 && chance(block, row + 5, salt) > 0.6;
            if ((y < top && !spire) || u < 0.04 || y > 0.9) continue;
            c = mix(middle, zenith, 0.4 + row * 0.25 + (u > 0.7 ? 0.2 : 0));
            const int wx = int(std::floor(u * 4)), wy = int(std::floor(y * 32));
            if ((wx == 1 || wx == 2) && std::fmod(y * 32, 1.0) < 0.55 && y > top + 0.025 &&
                chance(block * 8 + wx, wy * 4 + row, salt) > 0.55)
                c = mix(bright, row == 1 ? accent : low, 0.3);
        }
        if (y > 0.9) {
            c = mix(zenith, dark, (y - 0.9) * 6);
            if (std::sin(y * 230) > 0.5 && chance(int(x * 24), int(y * 64), salt) > 0.65) c = low;
        }
        return c;
    }

    // ---- blocky worlds, after Minecraft ----------------------------------

    // Rolling hills of cubes under a square sun.
    Colour overworld(double x, double y) const {
        const Cube b = cube_at(x, y, salt);
        Colour c = mix({70, 130, 235}, low, y * 1.1);
        if (std::max(std::abs(x - (faces_left ? 0.16 : 0.84)), std::abs(y - 0.17)) < 0.085) c = bright;
        const double cx = std::floor(x * 32), cy = std::floor(y * 32);
        if (cy >= 3 && cy <= 8 && chance(int(cx / 5), int(cy / 2), salt + 4) > 0.72) c = mix(c, {255, 255, 255}, 0.75);

        const auto ground = [&](int i) { return 9 + int(ridge_noise(i * 0.27, salt) * 5); };
        // Trees: a trunk, and a crown of leaves with gaps in it.
        for (int trunk = 2; trunk < 16; trunk += 5) {
            const int at = trunk + int(chance(trunk, 0, salt) * 2), floor = ground(at);
            const int across = std::abs(b.i - at), above = floor - b.j;
            if (across == 0 && above >= 1 && above <= 3) c = textured(b, {112, 82, 48});
            if (((above == 3 || above == 4) && across <= 2) || (above == 5 && across <= 1))
                c = textured(b, b.grain > 0.6 ? Colour{34, 94, 36} : Colour{56, 130, 48});
        }
        const int floor = ground(b.i);
        if (b.j >= floor) {
            Colour base = b.j < floor + 3 ? Colour{134, 96, 66} : Colour{125, 125, 130};
            c = textured(b, base);
            if (b.j == floor && b.v < 0.3 + 0.25 * b.grain) c = textured(b, {92, 164, 62});
            if (b.j >= floor + 3 && chance(b.i, b.j, salt + 5) > 0.82 && b.grain > 0.6)
                c = chance(b.i, b.j, salt + 6) > 0.5 ? accent : Colour{96, 220, 214};
        } else if (b.j >= 12) {
            c = mix({40, 96, 200}, bright, b.j == 12 && b.v < 0.25 ? 0.55 : b.grain * 0.15);
        }
        // A woolly cube of a sheep, grazing.
        const int sheep = faces_left ? 3 : 11, stands = ground(sheep);
        if (b.j == stands - 2 && b.i >= sheep && b.i <= sheep + 1) c = textured(b, {232, 232, 228});
        if (b.j == stands - 2 && b.i == sheep + 2) c = textured(b, {196, 160, 138});
        if (b.j == stands - 1 && (b.i == sheep || b.i == sheep + 1) && b.u > 0.3 && b.u < 0.7)
            c = textured(b, {150, 126, 110});
        // Some blocks have forgotten to fall.
        for (int n = 0; n < 4; ++n)
            if (b.i == int(chance(n, 7, salt) * 16) && b.j == 4 + int(chance(n, 8, salt) * 4))
                c = textured(b, n % 2 ? Colour{134, 96, 66} : Colour{125, 125, 130});
        return c;
    }

    // Tunnels, ore, torchlight and something molten below.
    Colour mineshaft(double x, double y) const {
        const Cube b = cube_at(x, y, salt);
        const double middle_row = 8.5 + 2.2 * std::sin(b.i * 0.42 + phase);
        const bool open = std::abs(b.j - middle_row) < 3.1 || (b.j > 2 && chance(b.i / 2, b.j / 2, salt) > 0.84);
        Colour c = textured(b, b.j > 12 ? Colour{74, 70, 84} : Colour{122, 120, 124});
        if (chance(b.i, b.j, salt + 1) > 0.84) {
            constexpr Colour ores[] = {{96, 226, 220}, {250, 206, 70}, {226, 50, 60}, {40, 40, 44}, {70, 220, 110}};
            if (chance(int(x * 48), int(y * 48), salt + 2) > 0.62)
                c = ores[int(chance(b.i, b.j, salt + 3) * 5)];
        }
        if (open) c = mix(c, {8, 6, 14}, 0.78);
        // Timber props and a rail along the main gallery.
        const int roof = int(std::ceil(middle_row - 3.1)), sill = int(std::floor(middle_row + 3.1));
        if (b.i % 5 == 2 && b.j >= roof && b.j <= sill && (b.u > 0.3 && b.u < 0.7))
            c = textured(b, {140, 102, 54});
        if (b.i % 5 >= 1 && b.i % 5 <= 3 && b.j == roof) c = textured(b, {160, 118, 62});
        if (b.j == sill) {
            if (b.v > 0.75 && b.u > 0.2 && b.u < 0.45) c = {112, 80, 46};
            if (b.v > 0.55 && b.v < 0.75) c = {198, 198, 206};
        }
        for (int torch = 0; torch < 16; torch += 5) {
            const double tx = (torch + 0.5) * kBlock;
            const double ty = (8.5 + 2.2 * std::sin(torch * 0.42 + phase) - 0.6) * kBlock;
            c = mix(c, {255, 168, 60}, 0.55 - std::hypot(x - tx, y - ty) * 3);
            if (std::abs(x - tx) < 0.008 && y > ty && y < ty + 0.05) c = {150, 110, 60};
            if (std::abs(x - tx) < 0.014 && std::abs(y - ty) < 0.017) c = {255, 238, 150};
        }
        if (b.j >= 15) c = mix({238, 90, 20}, {255, 220, 70}, b.grain);
        return c;
    }

    // Red caverns, a sea of fire and a door of black glass.
    Colour netherworld(double x, double y) const {
        const Cube b = cube_at(x, y, salt);
        Colour c = mix({40, 4, 8}, {150, 36, 20}, y);
        // Falls of lava from the roof.
        const int fall = faces_left ? 3 : 12;
        if (b.i == fall) c = mix({240, 96, 16}, {255, 214, 60}, chance(int(x * 64), int(y * 20), salt));
        const int roof = 1 + int(ridge_noise(b.i * 0.45, salt) * 4);
        const int floor = 12 + int(ridge_noise(b.i * 0.55, salt + 1) * 4);
        if (b.j < roof || (b.j >= floor && b.j < 14)) c = textured(b, {122, 34, 36});
        if ((b.j == roof || b.j == roof + 1) && chance(b.i / 2, 3, salt) > 0.68)
            c = mix({255, 206, 96}, {150, 90, 40}, b.grain);
        if (b.j >= 14) {
            c = mix({230, 74, 10}, {255, 210, 56}, ridge_noise(x * 14 + std::sin(y * 40) * 2, salt + 2));
            if (b.j == 14 && b.v < 0.2) c = {255, 236, 140};
        }
        // The portal: a frame four blocks wide and five tall.
        const int left = faces_left ? 7 : 5;
        const int px = b.i - left, py = b.j - 8;
        if (px >= 0 && px < 4 && py >= 0 && py < 5) {
            if (px == 0 || px == 3 || py == 0 || py == 4) {
                c = textured(b, {38, 20, 58});
            } else {
                const double dx = x - (left + 2) * kBlock, dy = y - 10.5 * kBlock;
                const double swirl_at = std::sin(std::atan2(dy, dx) * 3 + std::hypot(dx, dy) * 90 + phase);
                c = mix({86, 20, 170}, {214, 130, 255}, 0.5 + 0.5 * swirl_at);
            }
        }
        if (b.j == 13 && px >= -1 && px <= 4) c = textured(b, {122, 34, 36});
        return c;
    }

    // Pale islands and black pillars in an empty violet dark.
    Colour voidlands(double x, double y) const {
        const Cube b = cube_at(x, y, salt);
        Colour c = mix({4, 2, 12}, {48, 20, 70}, ridge_noise(x * 6 + y * 4, salt) * 0.8);
        if (chance(int(x * 64), int(y * 64), salt + 1) > 0.985) c = {190, 150, 220};
        // A great square eclipse.
        const double eclipse = std::max(std::abs(x - centre_x), std::abs(y - centre_y));
        if (eclipse < 0.105) c = eclipse > 0.085 ? Colour{200, 120, 230} : Colour{2, 0, 6};
        // Pillars, each crowned with a floating crystal.
        for (int n = 0; n < 4; ++n) {
            const int at = 1 + n * 4 + int(chance(n, 1, salt) * 2);
            const int top = 6 + int(chance(n, 2, salt) * 5);
            if ((b.i == at || b.i == at + 1) && b.j >= top && b.j < 13) c = textured(b, {44, 28, 62});
            const double gx = x - (at + 1) * kBlock, gy = y - (top - 0.9) * kBlock;
            const double diamond = std::abs(gx) + std::abs(gy);
            c = mix(c, {255, 120, 240}, 0.4 - std::hypot(gx, gy) * 5);
            if (diamond < 0.038) c = diamond < 0.018 ? Colour{255, 240, 255} : Colour{240, 100, 220};
        }
        const double reach = 1 - std::pow((b.i - 7.5) / 8.0, 2);
        const int under = 13 + int(reach * 2 + chance(b.i, 4, salt) * 1.4);
        if (b.j >= 12 && b.j <= under && reach > 0.08) c = textured(b, {222, 220, 160});
        // Small islands drifting further out.
        for (int n = 0; n < 3; ++n) {
            const int ix = (faces_left ? 0 : 9) + int(chance(n, 5, salt) * 4), iy = 1 + n * 3;
            if ((b.j == iy && b.i >= ix && b.i < ix + 3) || (b.j == iy + 1 && b.i == ix + 1))
                c = textured(b, {196, 194, 140});
        }
        return c;
    }

    // ---- motifs ----------------------------------------------------------

    // A colour from this dream's theme palette.
    Colour tone(int i) const { return hex(ink[i]); }

    // ---- the deep sea ----------------------------------------------------

    // Water from the surface down, clear above and black below.
    Colour deep_water(double y) const { return mix(tone(0), tone(2), std::min(1.0, y * 1.2)); }

    // Light falls through the water in slanted shafts that fade with depth.
    void shafts(Colour& c, double x, double y, double strength) const {
        const double ray = std::sin(x * 13 + 2 * std::sin(y * 4 + phase));
        if (y < 0.75 && ray > 0.62 + 0.3 * y) c = mix(c, tone(6), strength * (1 - y / 0.75));
    }

    // Sand on the sea bed, speckled with paler grains.
    void sand(Colour& c, double x, double y, double floor_at) const {
        if (y < floor_at) return;
        c = mix(tone(3), tone(4), 0.25 + 0.3 * chance(int(x * 48), int(y * 48), salt ^ 0x5A));
    }

    // A coral garden in clear shallows, with specks of light drifting up.
    Colour reef(double x, double y) const {
        Colour c = deep_water(y);
        shafts(c, x, y, 0.35);
        sand(c, x, y, 0.8 + 0.03 * std::sin(x * 9 + phase));
        for (const Segment& s : coral)
            if (on(s, x, y)) c = mix(tone(5), tone(4), 0.2 + 0.6 * y);
        if (chance(int(x * 60), int(y * 60), salt ^ 0xB0) > 0.99) c = tone(6);
        return c;
    }

    // A sunken hull lies tilted on the sea bed, its lamps still lit.
    Colour wreck(double x, double y) const {
        Colour c = deep_water(y);
        shafts(c, x, y, 0.3);
        sand(c, x, y, 0.8);
        const double hx = x - 0.5, hy = y - 0.74;
        const double u = hx * 0.98 + hy * 0.2, v = -hx * 0.2 + hy * 0.98;
        if (std::abs(u) < 0.34 && std::abs(v) < 0.045 + 0.02 * u) c = std::abs(v) > 0.035 ? tone(4) : tone(3);
        for (const double port : {-0.24, -0.12, 0.0, 0.12, 0.24}) {
            const double d = std::hypot(u - port, v);
            if (d < 0.014) c = tone(5);
            else if (d < 0.03) c = mix(c, tone(5), 0.3);
        }
        if (on(Segment{0.62, 0.62, 0.47, 0.16, 0.008}, x, y)) c = tone(3);
        return c;
    }

    // Hydrothermal vents on a black floor, their plumes lit from within.
    Colour trench(double x, double y) const {
        Colour c = mix(tone(2), tone(3), std::min(1.0, y * 1.5));
        const double vents[] = {0.2, 0.5, 0.8}, heights[] = {0.24, 0.42, 0.18};
        for (int i = 0; i < 3; ++i) {
            const double vx = vents[i], top = 0.9 - heights[i];
            if (y > top && y < 0.9 && std::abs(x - vx) < 0.025) c = tone(3);
            const double rise = top - y;
            if (y <= top && rise < 0.4) {
                const double sway = vx + 0.02 * std::sin(rise * 30 + phase) * rise * 3;
                const double spread = 0.015 + rise * 0.08;
                if (std::abs(x - sway) < spread) c = mix(c, tone(5), 0.7 * (1 - rise / 0.4));
            }
            if (std::hypot(x - vx, (y - top) * 2) < 0.04) c = tone(6);
        }
        sand(c, x, y, 0.9);
        if (chance(int(x * 80), int(y * 80), salt ^ 0xE1) > 0.993) c = tone(4);
        return c;
    }

    // A kelp forest rising from the sea bed to a surface full of light.
    Colour kelp(double x, double y) const {
        Colour c = mix(tone(6), tone(1), std::min(1.0, y * 2.2));
        for (int i = 0; i < 6; ++i) {
            const double base = (i + 0.5) / 6 + 0.03 * std::sin(i * 3.1 + phase);
            const double at = base + 0.05 * std::sin(y * 7 + i * 1.7 + phase) * y;
            if (y > 0.05 && std::abs(x - at) < 0.012 + 0.006 * std::sin(y * 40 + i)) c = tone(3);
            if (y > 0.05 && std::sin(y * 50 + i * 2.3) > 0.8 && std::abs(x - at) < 0.035) c = tone(4);
        }
        sand(c, x, y, 0.93);
        return c;
    }

    // ---- the frozen north ------------------------------------------------

    void stars(Colour& c, double x, double y) const {
        if (chance(int(x * 140), int(y * 140), salt ^ 0x77) > 0.993) c = tone(6);
    }

    // A snow-laden spruce: a dark body with pale snow along its tiers.
    void spruce(Colour& c, double x, double y, double at, double base, double height) const {
        const double dy = base - y;
        if (dy < 0 || dy > height) return;
        const double w = 0.045 * (1 - dy / height) + 0.004;
        if (std::abs(x - at) < w) c = std::abs(x - at) > w * 0.75 ? tone(3) : tone(0);
    }

    // The snowy ground, which rises and falls gently.
    double snow_line(double x) const { return 0.8 + 0.03 * ridge_noise(x * 6, salt); }

    // Curtains of aurora over a snowy valley.
    Colour aurora(double x, double y) const {
        Colour c = mix(tone(0), tone(1), std::min(1.0, y * 2));
        const double fold = 0.2 + 0.09 * std::sin(x * 4 + phase) + 0.04 * std::sin(x * 11 - phase);
        const double near = std::max(0.0, 1 - std::abs(y - fold) * 6);
        const double streak = 0.5 + 0.5 * std::sin(x * 70 + std::sin(y * 9 + phase) * 4);
        c = mix(c, tone(5), near * streak * 0.9);
        stars(c, x, y);
        if (y > snow_line(x)) c = mix(tone(3), tone(4), 0.3 * ridge_noise(x * 40 + y * 10, salt));
        for (const double at : {0.12, 0.3, 0.72, 0.9}) spruce(c, x, y, at, snow_line(at) + 0.02, 0.22);
        return c;
    }

    // A white-out: streaks of snow, a moon behind cloud, and one lit cabin.
    Colour blizzard(double x, double y) const {
        Colour c = mix(tone(3), tone(2), y);
        if (std::sin((x + y * 0.5) * 110 + std::sin(y * 7 + phase) * 2) > 0.7) c = mix(c, tone(6), 0.5);
        const double d = std::hypot(x - 0.28, y - 0.25);
        if (d < 0.1) c = mix(c, tone(6), 0.5 * (1 - d / 0.1));
        if (y > 0.8 && std::sin(x * 20 + y * 30) > 0.6) c = tone(4);
        // The cabin: walls, a sloping roof, and one window.
        const double cx = 0.72, base = 0.82, top = base - 0.2;
        if (std::abs(x - cx) < 0.06 && y > base - 0.12 && y < base) c = tone(0);
        if (y > top && y <= base - 0.12 && std::abs(x - cx) < 0.06 * (y - top) / 0.08) c = tone(0);
        if (std::abs(x - cx - 0.025) < 0.012 && std::abs(y - (base - 0.07)) < 0.012) c = tone(5);
        return c;
    }

    // A frozen lake under the moon, its ice cracked outward from points beneath.
    Colour frozen(double x, double y) const {
        const double shore = 0.5;
        if (y < shore) {
            Colour c = mix(tone(0), tone(2), y * 2);
            stars(c, x, y);
            const double moon = std::hypot(x - 0.7, y - 0.22);
            if (moon < 0.07) c = tone(6);
            else if (moon < 0.1) c = mix(c, tone(6), 0.3);
            return c;
        }
        const double depth = y - shore;
        Colour c = mix(tone(4), tone(1), 0.4 + depth * 1.2);
        if (std::abs(x - 0.7) < 0.03 + depth * 0.1) c = mix(c, tone(6), 0.6 - depth * 0.5);
        for (const Segment& s : cracks)
            if (on(s, x, y)) c = mix(c, tone(0), 0.8);
        if (x < 0.07 || x > 0.93) c = tone(3);
        return c;
    }

    // Wind-combed dunes of snow with ice spires standing on them.
    double dune_line(double x) const { return 0.66 + 0.06 * std::sin(x * 5 + phase) + 0.03 * std::sin(x * 13); }

    Colour drift(double x, double y) const {
        Colour c = mix(tone(0), tone(2), std::min(1.0, y * 1.4));
        if (chance(int(x * 110), int(y * 110), salt ^ 0x33) > 0.985) c = tone(3);
        if (y > dune_line(x)) {
            c = tone(3);
            if (std::sin((y - dune_line(x)) * 60 + x * 8) > 0.6) c = mix(c, tone(4), 0.5);
        }
        for (const double at : {0.2, 0.5, 0.82}) {
            const double dy = dune_line(at) + 0.03 - y, height = 0.26;
            if (dy < 0 || dy > height) continue;
            const double w = 0.03 * (1 - dy / height);
            if (std::abs(x - at) < w) c = x < at ? tone(6) : tone(4);
        }
        return c;
    }

    // ---- the gothic ------------------------------------------------------

    // Ashlar masonry: courses of stone, with joints offset from row to row.
    Colour masonry(double x, double y, Colour stone) const {
        const double row = std::floor(y * 16);
        const double joint = std::fmod(x * 8 + (std::fmod(row, 2) == 0 ? 0 : 0.5), 1.0);
        Colour c = mix(stone, tone(3), 0.2 * chance(int(x * 64), int(y * 64), salt ^ 0x44));
        if (std::fmod(y * 16, 1.0) < 0.08 || joint < 0.06) c = mix(c, tone(3), 0.7);
        return c;
    }

    // A candle: a pale stick, a gold flame with a bright heart, and warm light
    // spilling over the stone around it.
    void candle(Colour& c, double x, double y, double at, double base, double height) const {
        const double flame_y = base - height - 0.02;
        const double glow = std::max(0.0, 1 - std::hypot(x - at, y - flame_y) / 0.2);
        c = mix(c, tone(5), glow * 0.3);
        if (std::abs(x - at) < 0.008 && y < base && y > base - height) c = tone(6);
        const double f = std::hypot((x - at) / 0.012, (y - flame_y) / 0.025);
        if (f < 1) c = f < 0.5 ? tone(6) : tone(5);
    }

    // A pointed window of coloured glass, lit from behind and barred with lead.
    void lancet(Colour& c, double x, double y, double at, double top, double width, double bottom, Colour a,
                Colour b) const {
        const double d = std::abs(x - at);
        if (d > width / 2 || y < top || y > bottom || y < top + 1.6 * d) return;
        c = std::sin((x - at) * 90) > 0 ? a : b;
        if (std::fmod(y * 14, 1.0) < 0.12) c = mix(c, tone(0), 0.5);
        if (d < 0.004) c = tone(0);
    }

    // The cathedral: masonry walls, a rose window, and tall lancets of glass.
    Colour cathedral(double x, double y) const {
        Colour c = masonry(x, y, mix(tone(1), tone(0), y));
        const double rx = x - 0.5, ry = y - 0.24, rd = std::hypot(rx, ry);
        if (rd < 0.15) {
            const bool petal = std::sin(std::atan2(ry, rx) * 12 + phase) > 0;
            c = petal ? tone(4) : tone(5);
            if (rd < 0.04 || std::abs(rd - 0.09) < 0.008) c = tone(0);
        }
        for (const double at : {0.18, 0.4, 0.6, 0.82}) lancet(c, x, y, at, 0.42, 0.12, 0.9, tone(4), tone(5));
        candle(c, x, y, 0.3, 0.98, 0.1);
        candle(c, x, y, 0.7, 0.98, 0.1);
        return c;
    }

    // A crouched gargoyle on the parapet: a dark body and head, and eyes of gold.
    void gargoyle(Colour& c, double x, double y, double at) const {
        const double bx = (x - at) / 0.06, by = (y - 0.55) / 0.045;
        if (bx * bx + by * by < 1) c = tone(0);
        if (std::hypot(x - at - 0.05, y - 0.5) < 0.03) c = tone(0);
        if (on(Segment{at, 0.5, at - 0.12, 0.42, 0.012}, x, y)) c = tone(0);
        if (std::hypot(x - at - 0.06, y - 0.49) < 0.006) c = tone(5);
    }

    // Gargoyles on a battlemented parapet under a sky with a moon.
    Colour gargoyles(double x, double y) const {
        Colour c = mix(tone(0), tone(1), std::min(1.0, y * 1.6));
        if (std::sin(x * 220 + y * 25) > 0.996) c = tone(2);
        const double moon = std::hypot(x - 0.76, y - 0.2);
        if (moon < 0.06) c = tone(6);
        else if (moon < 0.1) c = mix(c, tone(6), 0.25);
        if (y > 0.64 || (y > 0.6 && std::fmod(x * 6, 1.0) >= 0.5)) c = masonry(x, y, tone(2));
        for (const double at : {0.14, 0.5, 0.86}) gargoyle(c, x, y, at);
        return c;
    }

    // A crypt seen end on: vaulted ribs rising from a vanishing point, and candles.
    Colour crypt(double x, double y) const {
        const double dx = x - 0.5, dy = y - 0.42, d = std::hypot(dx, dy);
        const double angle = std::atan2(dy, dx);
        Colour c = mix(tone(2), tone(3), std::min(1.0, d * 2));
        if (std::fmod(angle * 8 / kTau + 8, 1.0) < 0.1) c = mix(c, tone(0), 0.8);
        if (std::fmod(d * 8, 1.0) < 0.1) c = mix(c, tone(0), 0.6);
        for (const double at : {0.18, 0.5, 0.82}) candle(c, x, y, at, 0.9, 0.14);
        return c;
    }

    // A vigil: a wall of stone, a tall window at its heart, a row of candles and
    // embers drifting up.
    Colour vigil(double x, double y) const {
        Colour c = masonry(x, y, mix(tone(0), tone(1), y));
        lancet(c, x, y, 0.5, 0.12, 0.2, 0.7, tone(4), tone(5));
        for (int i = 0; i < 5; ++i) candle(c, x, y, 0.1 + 0.2 * i, 0.92, 0.12 + 0.02 * (i % 2));
        if (chance(int(x * 90), int(y * 90), salt ^ 0xE3) > 0.99) c = tone(5);
        return c;
    }

    // ---- wolves and werewolves -------------------------------------------

    // A wolf in profile, facing right, standing on the snow at base and scaled by
    // s: a body, a head with a long muzzle and a pricked ear, four legs and a low tail.
    void wolf(Colour& c, double x, double y, double at, double base, double s) const {
        const Colour fur = tone(0);
        if (std::pow((x - at) / (0.09 * s), 2) + std::pow((y - (base - 0.05 * s)) / (0.035 * s), 2) < 1) c = fur;
        if (std::hypot(x - at - 0.1 * s, y - (base - 0.1 * s)) < 0.03 * s) c = fur;
        for (const double leg : {-0.06, -0.035, 0.035, 0.06})
            if (on(Segment{at + leg * s, base - 0.04 * s, at + leg * s, base, 0.012 * s}, x, y)) c = fur;
        if (on(Segment{at + 0.12 * s, base - 0.1 * s, at + 0.17 * s, base - 0.09 * s, 0.012 * s}, x, y)) c = fur;
        if (on(Segment{at + 0.09 * s, base - 0.12 * s, at + 0.08 * s, base - 0.17 * s, 0.01 * s}, x, y)) c = fur;
        if (on(Segment{at - 0.09 * s, base - 0.06 * s, at - 0.17 * s, base - 0.11 * s, 0.01 * s}, x, y)) c = fur;
        if (std::hypot(x - at - 0.11 * s, y - (base - 0.105 * s)) < 0.004 * s) c = tone(5);
    }

    // A pack of wolves on the snow under an aurora, with a full moon.
    Colour pack(double x, double y) const {
        Colour c = mix(tone(0), tone(1), std::min(1.0, y * 2));
        stars(c, x, y);
        const double moon = std::hypot(x - 0.3, y - 0.24);
        if (moon < 0.09) c = tone(6);
        else if (moon < 0.13) c = mix(c, tone(6), 0.25);
        const double fold = 0.35 + 0.06 * std::sin(x * 5 + phase);
        c = mix(c, tone(5), std::max(0.0, 1 - std::abs(y - fold) * 8) * 0.5);
        if (y > snow_line(x) + 0.03) c = mix(tone(3), tone(4), 0.25 * ridge_noise(x * 40 + y * 10, salt));
        wolf(c, x, y, 0.18, 0.86, 1.0);
        wolf(c, x, y, 0.44, 0.93, 1.3);
        wolf(c, x, y, 0.7, 0.88, 1.05);
        return c;
    }

    // A werewolf, upright and howling, with its muzzle to the sky and gold eyes.
    void werewolf(Colour& c, double x, double y, double at, double base, double s) const {
        const Colour fur = tone(0);
        if (std::pow((x - at) / (0.05 * s), 2) + std::pow((y - (base - 0.2 * s)) / (0.1 * s), 2) < 1) c = fur;
        for (const double leg : {-0.03, 0.03})
            if (on(Segment{at + leg * s, base - 0.1 * s, at + leg * 1.3 * s, base, 0.02 * s}, x, y)) c = fur;
        for (const double arm : {-1.0, 1.0})
            if (on(Segment{at + arm * 0.05 * s, base - 0.25 * s, at + arm * 0.12 * s, base - 0.4 * s, 0.015 * s}, x, y))
                c = fur;
        if (std::hypot(x - at, y - (base - 0.34 * s)) < 0.04 * s) c = fur;
        if (on(Segment{at, base - 0.36 * s, at - 0.01 * s, base - 0.46 * s, 0.018 * s}, x, y)) c = fur;
        for (const double ear : {-1.0, 1.0})
            if (on(Segment{at + ear * 0.03 * s, base - 0.37 * s, at + ear * 0.05 * s, base - 0.43 * s, 0.01 * s}, x, y))
                c = fur;
        for (const double eye : {-0.015, 0.015})
            if (std::hypot(x - at - eye * s, y - (base - 0.345 * s)) < 0.005 * s) c = tone(5);
    }

    // Werewolves howl at a full moon above a battlemented parapet.
    Colour howl(double x, double y) const {
        Colour c = mix(tone(0), tone(1), std::min(1.0, y * 1.6));
        const double moon = std::hypot(x - 0.5, y - 0.3);
        if (moon < 0.16) c = tone(6);
        else if (moon < 0.2) c = mix(c, tone(6), 0.25);
        if (y > 0.72 || (y > 0.68 && std::fmod(x * 6, 1.0) >= 0.5)) c = masonry(x, y, tone(2));
        werewolf(c, x, y, 0.22, 0.72, 0.75);
        werewolf(c, x, y, 0.5, 0.72, 1.1);
        werewolf(c, x, y, 0.8, 0.72, 0.9);
        return c;
    }

    Colour sky(double x, double y) const {
        const double wave = y + 0.05 * std::sin(x * swirl + phase + 6 * y) +
                            0.025 * std::sin(x * swirl * 2.7 - y * 17);
        const double t = wave / horizon;
        Colour c = t < 0.55 ? mix(zenith, middle, t / 0.55) : mix(middle, low, (t - 0.55) / 0.45);
        if (std::sin(wave * 46 + 3 * std::sin(x * 7 + phase)) > 0.82) c = mix(c, bright, 0.16);
        return c;
    }

    // Sky, a far range of soft hills, and a chequered plain that ripples.
    Colour land(double x, double y) const {
        if (y < horizon) {
            const double ridge = horizon - 0.05 - 0.04 * std::sin(x * 9 + phase) - 0.02 * std::sin(x * 23);
            return y > ridge ? mix(dark, middle, (horizon - y) * 6) : sky(x, y);
        }
        const double depth = 0.11 / (y - horizon + 0.012);
        const double across = (x - 0.5) * depth * 22 + 0.5 * std::sin(depth * 1.7 + phase);
        const bool odd = (int(std::floor(across)) + int(std::floor(depth * 9))) & 1;
        return mix(odd ? dark : pale, low, 0.85 - (y - horizon) * 7);
    }

    // Open grass with soft furrows, for places where stones stand.
    Colour meadow(double x, double y) const {
        if (y < horizon) return land(x, y);
        const double depth = y - horizon;
        const double furrow = std::sin(depth * 70 + 3 * std::sin(x * 8 + phase));
        Colour c = mix(mix({70, 118, 62}, dark, 0.3), low, 0.5 - depth * 3);
        if (furrow > 0.55) c = mix(c, pale, 0.25);
        if (chance(int(x * 64), int(y * 64), salt) > 0.985) c = bright;
        return c;
    }

    // A plain round sun or moon.
    void disc(Colour& c, double x, double y, double cx, double cy, double r) const {
        const double d = std::hypot(x - cx, y - cy) / r;
        if (d < 1.35) c = mix(c, bright, d < 1 ? 1 : 0.25);
    }

    // A skein of birds, far off.
    void birds(Colour& c, double x, double y, double cx, double cy) const {
        for (int n = 0; n < 5; ++n) {
            const double u = x - cx - (n - 2) * 0.075, v = y - cy - std::abs(n - 2) * 0.035;
            if (std::abs(u) < 0.034 && std::abs(v + std::abs(u) * 0.7 - 0.012) < 0.01) c = zenith;
        }
    }

    void fir(Colour& c, double x, double y, double at, double base, double height) const {
        const double up = (base - y) / height;
        const double tier = std::fmod(std::max(up, 0.0) * 3, 1.0);
        if (up >= 0 && up < 1 && std::abs(x - at) < height * 0.34 * (1 - up) * (1.3 - tier * 0.6))
            c = mix(zenith, dark, tier * 0.6);
    }

    void cactus(Colour& c, double x, double y, double at, double base, double height) const {
        const double u = (x - at) / height, up = (base - y) / height;
        const bool trunk = std::abs(u) < 0.1 && up >= 0 && up < 1;
        const bool left = (u > -0.4 && u < 0 && std::abs(up - 0.42) < 0.08) ||
                          (std::abs(u + 0.34) < 0.08 && up > 0.4 && up < 0.75);
        const bool right = (u < 0.42 && u > 0 && std::abs(up - 0.28) < 0.08) ||
                           (std::abs(u - 0.36) < 0.08 && up > 0.26 && up < 0.58);
        if (trunk || left || right) c = mix({54, 112, 70}, zenith, u > 0.02 ? 0.55 : 0.15);
    }

    void stone(Colour& c, double x, double y, const Stone& st) const {
        const double u = (x - st.x) / st.w, up = (st.base - y) / st.h;
        // Weathered, rounded tops that lean a little.
        const double side_on = std::abs(u - 0.2 * up * std::sin(st.x * 40));
        if (up >= -0.04 && up < 1.07 - 0.18 * u * u && side_on < 1.22) c = zenith;  // outline
        if (up >= 0 && up < 1 - 0.18 * u * u && side_on < 1) {
            // Lit from the left, whatever the sky is doing.
            c = mix({214, 208, 196}, {84, 80, 100}, 0.5 + 0.5 * u);
            // Ogham: notches along a carved stem line.
            if (up > 0.18 && up < 0.82 &&
                (std::abs(u) < 0.14 || (std::fmod(up * 9, 2.0) < 0.75 && std::abs(u) < 0.65)))
                c = zenith;
            if (std::sin(x * 190 + st.x * 70) * std::sin(y * 150) > 0.75) c = mix(c, accent, 0.45);
        }
    }

    void orb(Colour& c, double x, double y, const Orb& o, bool shadowed) const {
        // Shadows fall where nothing could cast them from.
        const double ground = horizon + (horizon - o.y) * 0.8 + 0.03;
        const double sx = (x - o.x - 0.09) / (o.r * 2.4), sy = (y - ground) / (o.r * 0.45);
        if (shadowed && y > horizon && sx * sx + sy * sy < 1) c = mix(c, zenith, 0.7);
        const double dx = (x - o.x) / o.r, dy = (y - o.y) / o.r;
        if (dx * dx + dy * dy < 1) {
            const double lit = std::hypot(dx + 0.4, dy + 0.4);
            c = lit < 0.35 ? bright : mix(accent, zenith, lit - 0.5);
        }
        const double ring = std::hypot(dx * 0.55 + dy * 0.2, dy * 1.9 - dx * 0.35);
        if (ring > 0.92 && ring < 1.08 && (dy > 0 || dx * dx + dy * dy > 1)) c = bright;
    }

    void apparition(Colour& c, double x, double y, double cx, double cy, double size, int subject,
                    bool weeps) const {
        const double ex = (x - cx) / size, ey = (y - cy) / size;
        if (weeps && subject < 2) {
            // Drips are measured in units of the thing that sheds them.
            for (const Drip& d : drips) {
                const double top = 0.3, end = 0.5 + d.length;
                const double taper = d.width * (1 - 0.6 * (ey - top) / (end - top));
                if (ey > top && ey < end && std::abs(ex - d.x) < taper)
                    c = mix(bright, accent, (ey - top) / d.length);
                if (std::hypot(ex - d.x, ey - end) < d.width * 0.9) c = accent;
            }
        }
        if (subject == 0) {
            const double lid = 0.66 * (1 - ex * ex);
            if (std::abs(ex) < 1 && std::abs(ey) < lid) {
                c = mix(bright, low, ey * ey * 1.6);
                const double iris = std::hypot(ex - gaze, ey);
                if (iris < 0.46) c = std::sin(std::atan2(ey, ex - gaze) * 13) > 0 ? accent : middle;
                if (iris < 0.2) c = zenith;
                if (std::hypot(ex - gaze + 0.13, ey + 0.13) < 0.08) c = bright;
            } else if (std::abs(ex) < 1.12 && std::abs(ey) < 0.66 * (1.25 - ex * ex)) {
                c = dark;
            }
        } else if (subject == 1) {
            // The clock sags to one side, as if left out in the sun.
            const double sag = ey - 0.45 * std::max(0.0, ex + 0.2) * std::max(0.0, ex + 0.2) -
                               0.08 * std::sin(ex * 6 + phase);
            const double r = std::hypot(ex, sag * 1.15);
            if (r < 1) {
                const double angle = std::atan2(sag, ex);
                c = mix(bright, low, r * r * 0.7);
                if (r > 0.68 && r < 0.82 && std::cos(angle * 12) > 0.8) c = zenith;
                const auto hand = [&](double at, double length) {
                    return r < length && std::cos(angle - at) > 0 && std::abs(std::sin(angle - at)) * r < 0.06;
                };
                if (hand(hour, 0.45) || hand(minute, 0.72) || r < 0.1) c = zenith;
                if (r > 0.86) c = accent;
            }
        } else if (subject == 2) {
            const double fx = (faces_left ? ex : -ex) * 1.25, fy = ey * 1.25 - 0.12 * std::sin(fx * 3 + phase);
            const bool body = fx * fx + fy * fy * 3.4 < 1;
            const bool tail = fx > 0.8 && fx < 1.5 && std::abs(fy) < (fx - 0.75) * 0.75;
            const bool fin = fx > -0.3 && fx < 0.4 && fy < 0 && fy > -0.8 + std::abs(fx) * 0.5;
            if (tail || fin) c = std::sin(fy * 28 + fx * 9) > 0 ? accent : dark;
            if (body) {
                c = std::sin(fx * 19) * std::sin(fy * 23 + fx * 5) > 0.15 ? pale : accent;
                c = mix(c, fy > 0 ? bright : zenith, std::abs(fy) * 1.2);
                if (std::hypot(fx + 0.6, fy + 0.08) < 0.17) c = bright;
                if (std::hypot(fx + 0.64, fy + 0.08) < 0.08) c = zenith;
                // A tiny lit window in its side.
                if (std::abs(fx - 0.05) < 0.11 && std::abs(fy) < 0.14)
                    c = std::abs(fx - 0.05) < 0.015 || std::abs(fy) < 0.015 ? zenith : bright;
            }
        }

        if (subject == 3) {
            // Three spirals turning about one another.
            const double r = std::hypot(ex, ey);
            if (r < 1.18) c = r > 1.03 ? accent : mix(zenith, dark, r);
            for (int arm = 0; arm < 3; ++arm) {
                const double at = arm * 2.0944 - 1.5708 + gaze;
                const double ax = ex - 0.5 * std::cos(at), ay = ey - 0.5 * std::sin(at);
                const double d = std::hypot(ax, ay);
                if (d < 0.5 && std::cos(std::atan2(ay, ax) - at + d * 17) > 0.15)
                    c = mix(bright, low, d * 1.4);
            }
        } else if (subject == 4) {
            // Waxing, full and waning.
            const double full = std::hypot(ex, ey);
            if (full < 0.62) {
                c = mix(bright, low, full * full);
                if (std::sin(ex * 11 + phase) * std::sin(ey * 13) > 0.5) c = mix(c, middle, 0.35);
            } else if (full < 0.72) {
                c = mix(c, bright, 0.35);
            }
            for (const double side_of : {-1.0, 1.0}) {
                const double mx = ex - side_of * 1.22;
                if (std::hypot(mx, ey) < 0.55 && std::hypot(mx - side_of * 0.32, ey) > 0.5) c = bright;
            }
        } else if (subject == 5) {
            // The horned one watches, wearing a torc.
            for (const Segment& limb : antlers)
                if (on(limb, ex, ey)) c = mix(bright, pale, -ey * 0.4);
            const double jaw = 0.5 - 0.22 * std::max(0.0, ey);
            if ((ex / jaw) * (ex / jaw) + (ey / 0.75) * (ey / 0.75) < 1) {
                c = mix(dark, zenith, std::abs(ex) * 1.6);
                // Leaves for a beard and brow.
                if (std::abs(ey + 0.05 * std::cos(ex * 9)) > 0.3 && std::sin(ex * 17 + ey * 9) * std::sin(ey * 19) > 0.1)
                    c = mix(pale, dark, 0.35);
                const double gx = std::abs(ex) - 0.19;
                if (gx * gx + (ey + 0.08) * (ey + 0.08) * 3 < 0.014) c = bright;
            }
            const double torc = std::hypot(ex, (ey - 0.55) * 1.3);
            if (torc > 0.44 && torc < 0.6 && ey > 0.62) c = std::sin(ex * 38) > -0.2 ? accent : bright;
            for (const double end : {-0.5, 0.5})
                if (std::hypot(ex - end, ey - 0.68) < 0.11) c = bright;
        }
    }

    // A staircase to nowhere.
    void stairs(Colour& c, double x, double y, double left, double bottom) const {
        for (int step = 0; step < 7; ++step) {
            const double w = 0.15 - step * 0.013, h = 0.035;
            const double bx = left + step * 0.027, by = bottom - step * 0.062;
            if (x > bx && x < bx + w && y > by - h && y < by)
                c = y < by - h * 0.65 ? bright : mix(pale, dark, step / 8.0);
            if (x > bx + w && x < bx + w + 0.018 && y > by - h && y < by) c = zenith;
        }
    }

    // A door standing alone, opening on another sky.
    void door(Colour& c, double x, double y, double at, double base, double w, double h) const {
        const double dx = x - at, top = base - h;
        const bool arch = std::hypot(dx, y - top) < w;
        if (arch || (std::abs(dx) < w && y >= top && y < base)) {
            c = sky(1 - x, std::fmod(std::abs(base - y) * 1.6, horizon));
            c = {255 - c.r, 255 - c.g, 255 - c.b};
            if (std::sin(x * 211) * std::sin(y * 173) > 0.86) c = bright;
            if (std::abs(dx) > w * 0.78 || (arch && y < top && std::hypot(dx, y - top) > w * 0.78))
                c = accent;
        }
        const double cast = (y - base) * (faces_left ? 1.3 : -1.3);
        if (y >= base && y < base + 0.12 && std::abs(dx - cast) < w) c = mix(c, zenith, 0.75);
    }

    // The tree of life, held within a ring.
    void life_tree(Colour& c, double x, double y, double tx, double ty, double scale) const {
        const double u = (x - tx) / scale, v = (y - ty) / scale, r = std::hypot(u, v);
        constexpr double radius = 0.15;
        if (r < radius) {
            c = mix(c, bright, 0.45);
            for (const Segment& limb : tree)
                if (on(limb, u, v)) c = mix(dark, zenith, 0.4);
        }
        if (r >= radius && r < radius + 0.022)
            c = std::sin(std::atan2(v, u) * 16) > 0 ? accent : bright;
    }

    // Rock with a grassed top and a ragged underside.
    void island(Colour& c, double x, double y, double at, double top, double half) const {
        const double u = (x - at) / half;
        if (std::abs(u) >= 1) return;
        const double under = top + half * (0.95 * (1 - u * u) + 0.16 * std::abs(std::sin(u * 11 + at * 9)));
        if (y >= top - 0.012 && y < under) {
            c = mix(dark, zenith, (y - top) / (under - top));
            if (std::sin(y * 140 + 3 * std::sin(x * 25)) > 0.6) c = mix(c, accent, 0.35);
            if (y < top + 0.028) c = (int(std::floor(x * 28)) & 1) ? pale : bright;
        }
    }

    // A frame of two strands plaited over and under each other.
    void knotwork(Colour& c, double x, double y) const {
        const double edge = std::min({x, y, 1 - x, 1 - y});
        constexpr double band = 0.078;
        if (edge < band) {
            const double along = std::min(y, 1 - y) < std::min(x, 1 - x) ? x : y;
            const double across = edge / band - 0.5;
            const double turn = (along - band) / (1 - 2 * band) * 3.14159265 * 14;
            c = zenith;
            if (std::min(along, 1 - along) < band) {
                // Corner bosses: a ringed knot.
                const double cx = std::min(x, 1 - x) / band - 0.5, cy = std::min(y, 1 - y) / band - 0.5;
                const double r = std::hypot(cx, cy);
                if (r < 0.46) c = r > 0.3 || r < 0.14 ? bright : accent;
            } else {
                const double wave = 0.27 * std::sin(turn);
                const bool first = std::abs(across - wave) < 0.19, second = std::abs(across + wave) < 0.19;
                // Which strand lies on top swaps at every crossing.
                const bool first_over = std::cos(turn) > 0;
                if (first && (!second || first_over))
                    c = std::abs(across - wave) < 0.11 ? bright : dark;
                else if (second)
                    c = std::abs(across + wave) < 0.11 ? accent : dark;
            }
        }
    }

    Rng rng;
    uint64_t salt;
    Colour zenith, middle, low, dark, pale, accent, bright;
    int layout, subject;
    double horizon, swirl, phase, centre_x, centre_y, centre_r, gaze;
    double door_x, door_w, door_h, door_base, stair_x, hour, minute;
    bool faces_left, has_stairs, has_door, has_knotwork;
    std::vector<Drip> drips;
    std::vector<Orb> orbs;
    std::vector<Stone> stones;
    std::vector<Segment> tree, antlers, grove;
    std::vector<Segment> coral, cracks;  // the reef's corals and the lake's ice cracks
    Palette ink{};                       // the newer themes' palette; unused by the first eighteen
};

}  // namespace

Image dream(uint32_t side, uint64_t seed, int layout) {
    const Scene scene(seed, layout);

    // Ordered dithering onto coarse channel levels keeps it looking like pixel art.
    constexpr int bayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    Image image;
    image.side = side;
    image.pixels.reserve(size_t(side) * side);
    for (uint32_t y = 0; y < side; ++y) {
        for (uint32_t x = 0; x < side; ++x) {
            const Colour c = scene.shade((x + 0.5) / side, (y + 0.5) / side);
            const double nudge = (bayer[(y / 5) % 4][(x / 5) % 4] / 16.0 - 0.47) * 22;
            const auto level = [&](double v) {
                return uint32_t(std::clamp(std::round((v + nudge) / 17) * 17, 0.0, 255.0));
            };
            image.pixels.push_back(level(c.r) << 16 | level(c.g) << 8 | level(c.b));
        }
    }
    return image;
}

}  // namespace pb
