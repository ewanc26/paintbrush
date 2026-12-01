#include "image.h"

#include <zlib.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace pb {
namespace {

constexpr std::array<uint8_t, 8> kSignature{0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
// Bounds the memory a hostile header can request.
constexpr uint32_t kMaxSide = 4096;

uint32_t be32(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
}

uint8_t paeth(int a, int b, int c) {
    const int p = a + b - c;
    const int pa = std::abs(p - a), pb_ = std::abs(p - b), pc = std::abs(p - c);
    if (pa <= pb_ && pa <= pc) return uint8_t(a);
    return uint8_t(pb_ <= pc ? b : c);
}

void put32(std::vector<uint8_t>& out, uint32_t v) {
    for (int shift = 24; shift >= 0; shift -= 8) out.push_back(uint8_t(v >> shift));
}

void chunk(std::vector<uint8_t>& out, const char* type, const std::vector<uint8_t>& data) {
    put32(out, uint32_t(data.size()));
    const size_t start = out.size();
    out.insert(out.end(), type, type + 4);
    out.insert(out.end(), data.begin(), data.end());
    put32(out, uint32_t(crc32(0, out.data() + start, uInt(out.size() - start))));
}

}  // namespace

Image read_png(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error(path + ": cannot open file");
    const std::vector<uint8_t> file{std::istreambuf_iterator<char>(in), {}};
    const auto fail = [&](const std::string& why) { return std::runtime_error(path + ": " + why); };

    if (file.size() < 8 || !std::equal(kSignature.begin(), kSignature.end(), file.begin()))
        throw fail("not a PNG image");

    uint32_t width = 0, height = 0;
    int depth = 0, colour = -1;
    std::vector<uint8_t> compressed, palette, alpha;
    bool ended = false;
    for (size_t at = 8; at + 12 <= file.size() && !ended;) {
        const uint32_t length = be32(&file[at]);
        if (length > file.size() - at - 12) throw fail("truncated PNG chunk");
        const std::string type(file.begin() + at + 4, file.begin() + at + 8);
        const uint8_t* data = file.data() + at + 8;
        if (crc32(0, file.data() + at + 4, length + 4) != be32(data + length))
            throw fail("corrupt PNG chunk " + type);
        if (type == "IHDR") {
            if (length != 13) throw fail("bad PNG header");
            width = be32(data);
            height = be32(data + 4);
            depth = data[8];
            colour = data[9];
            if (data[10] != 0 || data[11] != 0) throw fail("unsupported PNG compression or filter");
            if (data[12] != 0) throw fail("interlaced PNGs are not supported");
        } else if (type == "PLTE") {
            palette.assign(data, data + length);
        } else if (type == "tRNS") {
            if (colour != 3) throw fail("colour-key transparency is not supported");
            alpha.assign(data, data + length);
        } else if (type == "IDAT") {
            compressed.insert(compressed.end(), data, data + length);
        } else if (type == "IEND") {
            ended = true;
        }
        at += size_t(length) + 12;
    }
    if (!ended || colour < 0) throw fail("truncated PNG");
    if (width != height)
        throw fail("the canvas must be square, got " + std::to_string(width) + "x" +
                   std::to_string(height));
    if (width == 0 || width > kMaxSide) throw fail("canvas side must be between 1 and 4096");
    const bool indexed = colour == 3;
    if (indexed ? (depth != 1 && depth != 2 && depth != 4 && depth != 8)
                : ((colour != 2 && colour != 6) || depth != 8))
        throw fail("use an 8-bit RGB, 8-bit RGBA or indexed PNG");

    const size_t channels = colour == 2 ? 3 : colour == 6 ? 4 : 1;
    const size_t stride = (size_t(width) * channels * depth + 7) / 8;
    const size_t step = indexed ? 1 : channels;
    std::vector<uint8_t> raw((stride + 1) * height);
    uLongf size = uLongf(raw.size());
    if (uncompress(raw.data(), &size, compressed.data(), uLong(compressed.size())) != Z_OK ||
        size != raw.size())
        throw fail("corrupt PNG pixel data");

    Image image;
    image.side = width;
    image.pixels.reserve(size_t(width) * height);
    std::vector<uint8_t> previous(stride, 0), row(stride);
    for (uint32_t y = 0; y < height; ++y) {
        const uint8_t* line = raw.data() + y * (stride + 1);
        const int filter = line[0];
        if (filter > 4) throw fail("unknown PNG row filter");
        for (size_t i = 0; i < stride; ++i) {
            const int a = i >= step ? row[i - step] : 0;
            const int b = previous[i];
            const int c = i >= step ? previous[i - step] : 0;
            const int add = filter == 0   ? 0
                            : filter == 1 ? a
                            : filter == 2 ? b
                            : filter == 3 ? (a + b) / 2
                                          : paeth(a, b, c);
            row[i] = uint8_t(line[i + 1] + add);
        }
        for (uint32_t x = 0; x < width; ++x) {
            uint32_t rgb = 0;
            unsigned opacity = 255;
            if (indexed) {
                const size_t bit = size_t(x) * depth;
                const unsigned index = (row[bit / 8] >> (8 - depth - bit % 8)) & ((1u << depth) - 1);
                if (size_t(index) * 3 + 2 >= palette.size()) throw fail("palette index out of range");
                rgb = (uint32_t(palette[index * 3]) << 16) | (uint32_t(palette[index * 3 + 1]) << 8) |
                      palette[index * 3 + 2];
                if (index < alpha.size()) opacity = alpha[index];
            } else {
                const uint8_t* p = &row[x * channels];
                rgb = (uint32_t(p[0]) << 16) | (uint32_t(p[1]) << 8) | p[2];
                if (channels == 4) opacity = p[3];
            }
            if (opacity == 0) rgb = 0xFFFFFF;  // transparent reads as white
            else if (opacity != 255)
                throw fail("(" + std::to_string(x) + "," + std::to_string(y) +
                           "): pixels must be fully opaque or fully transparent");
            image.pixels.push_back(rgb);
        }
        previous = row;
    }
    return image;
}

void write_png(const std::string& path, const Image& image) {
    std::vector<uint8_t> raw;
    raw.reserve((size_t(image.side) * 3 + 1) * image.side);
    for (uint32_t y = 0; y < image.side; ++y) {
        raw.push_back(0);
        for (uint32_t x = 0; x < image.side; ++x) {
            const uint32_t p = image.pixels[size_t(y) * image.side + x];
            raw.push_back(uint8_t(p >> 16));
            raw.push_back(uint8_t(p >> 8));
            raw.push_back(uint8_t(p));
        }
    }
    uLongf size = compressBound(uLong(raw.size()));
    std::vector<uint8_t> packed(size);
    if (compress2(packed.data(), &size, raw.data(), uLong(raw.size()), 9) != Z_OK)
        throw std::runtime_error(path + ": compression failed");
    packed.resize(size);

    std::vector<uint8_t> out(kSignature.begin(), kSignature.end());
    std::vector<uint8_t> header;
    put32(header, image.side);
    put32(header, image.side);
    header.insert(header.end(), {8, 2, 0, 0, 0});
    chunk(out, "IHDR", header);
    chunk(out, "IDAT", packed);
    chunk(out, "IEND", {});
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(out.data()), std::streamsize(out.size()));
    file.close();
    if (!file) throw std::runtime_error(path + ": cannot write file");
}

}  // namespace pb
