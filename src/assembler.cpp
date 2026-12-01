#include "assembler.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>
#include <set>
#include <stdexcept>
#include <vector>

#include "canvas.h"
#include "opcodes.h"
#include "painter.h"

namespace pb {
namespace {

constexpr uint32_t kMax24 = 0xFFFFFF;

class Assembler {
public:
    Assembler(const std::string& source, const std::string& path) : s_(source), path_(path) {}

    // The pattern of every cell of the program, without the closing eof.
    const SourceMap& map() const { return map_; }

    std::vector<uint32_t> run() {
        // Explicit patterns are reserved first so $names never collide with them.
        for (size_t i = 0; i + 6 < s_.size(); ++i)
            if (s_[i] == '#' && is_hex6(s_.substr(i + 1, 6)))
                used_.insert(uint32_t(std::stoul(s_.substr(i + 1, 6), nullptr, 16)));
        while (skip(), pos_ < s_.size()) {
            const int line = line_;
            token();
            map_.lines.resize(out_.size(), line);
        }
        map_.lines.push_back(line_);  // the closing eof
        for (const auto& [name, pattern] : names_) map_.names[pattern] = name;
        return std::move(out_);
    }

private:
    std::runtime_error fail(const std::string& why) const {
        return std::runtime_error(path_ + ":" + std::to_string(line_) + ": " + why);
    }

    static bool is_hex6(const std::string& t) {
        if (t.size() != 6) return false;
        for (char c : t)
            if (!std::isxdigit(static_cast<unsigned char>(c))) return false;
        return true;
    }

    void skip() {
        while (pos_ < s_.size()) {
            if (s_[pos_] == ';') {
                while (pos_ < s_.size() && s_[pos_] != '\n') ++pos_;
            } else if (std::isspace(static_cast<unsigned char>(s_[pos_]))) {
                if (s_[pos_++] == '\n') ++line_;
            } else {
                break;
            }
        }
    }

    void op(Op o) { out_.push_back(find_op(uint32_t(o))->pattern); }
    void raw(uint32_t value) { out_.push_back(value); }

    void bytes(Op kind, const std::string& data) {
        if (data.size() > kMax24) throw fail("literal is too long");
        op(kind);
        raw(uint32_t(data.size()));
        for (size_t i = 0; i < data.size(); i += 3) {
            uint32_t p = 0;
            for (size_t j = 0; j < 3; ++j)
                p = (p << 8) | (i + j < data.size() ? static_cast<unsigned char>(data[i + j]) : 0);
            raw(p);
        }
    }

    int hex_digit() {
        if (pos_ >= s_.size() || !std::isxdigit(static_cast<unsigned char>(s_[pos_]))) return -1;
        const char c = s_[pos_++];
        return c <= '9' ? c - '0' : (c | 32) - 'a' + 10;
    }

    void utf8(std::string& out, uint32_t cp) {
        if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) throw fail("invalid code point");
        if (cp < 0x80) {
            out += char(cp);
            return;
        }
        const int extra = cp < 0x800 ? 1 : cp < 0x10000 ? 2 : 3;
        out += char(((0xF00 >> (extra + 1)) & 0xFF) | (cp >> (6 * extra)));
        for (int i = extra - 1; i >= 0; --i) out += char(0x80 | ((cp >> (6 * i)) & 0x3F));
    }

    std::string quoted(char quote) {
        std::string out;
        ++pos_;
        while (true) {
            if (pos_ >= s_.size() || s_[pos_] == '\n') throw fail("unterminated literal");
            char c = s_[pos_++];
            if (c == quote) return out;
            if (c != '\\') {
                out += c;
                continue;
            }
            if (pos_ >= s_.size()) throw fail("unterminated escape");
            c = s_[pos_++];
            static const std::string from = "abfnrtv\\\"'?", to = "\a\b\f\n\r\t\v\\\"'?";
            if (const auto i = from.find(c); i != std::string::npos) {
                out += to[i];
            } else if (c >= '0' && c <= '7') {
                int v = c - '0';
                for (int n = 0; n < 2 && pos_ < s_.size() && s_[pos_] >= '0' && s_[pos_] <= '7'; ++n)
                    v = v * 8 + (s_[pos_++] - '0');
                if (v > 255) throw fail("octal escape out of range");
                out += char(v);
            } else if (c == 'x') {
                int v = hex_digit(), d;
                if (v < 0) throw fail("\\x needs hex digits");
                while ((d = hex_digit()) >= 0)
                    if ((v = v * 16 + d) > 255) throw fail("hex escape out of range");
                out += char(v);
            } else if (c == 'u' || c == 'U') {
                uint32_t cp = 0;
                for (int n = c == 'u' ? 4 : 8; n > 0; --n) {
                    const int d = hex_digit();
                    if (d < 0) throw fail("short universal character escape");
                    cp = cp * 16 + uint32_t(d);
                }
                utf8(out, cp);
            } else {
                throw fail(std::string("unknown escape \\") + c);
            }
        }
    }

    std::string word() {
        const size_t start = pos_;
        while (pos_ < s_.size() && !std::isspace(static_cast<unsigned char>(s_[pos_])) && s_[pos_] != ';')
            ++pos_;
        return s_.substr(start, pos_ - start);
    }

    uint32_t name_pattern(const std::string& name) {
        if (const auto it = names_.find(name); it != names_.end()) return it->second;
        uint32_t hash = 2166136261u;
        for (unsigned char c : name) hash = (hash ^ c) * 16777619u;
        uint32_t pattern = hash & kMax24;
        while (pattern == kNop || near_instruction(pattern) || used_.count(pattern))
            pattern = (pattern * 1103515245u + 12345u) & kMax24;
        used_.insert(pattern);
        return names_[name] = pattern;
    }

    void number(std::string text) {
        if (text[0] == '-') {
            op(Op::Neg_);
            text.erase(0, 1);
        }
        bool plain = !text.empty() && text.size() <= 8 && (text == "0" || text[0] != '0');
        for (char c : text) plain = plain && std::isdigit(static_cast<unsigned char>(c));
        if (plain && std::stoul(text) <= kMax24) {
            op(Op::Lit_);
            raw(uint32_t(std::stoul(text)));
        } else {
            bytes(Op::Num_, text);
        }
    }

    void token() {
        const char c = s_[pos_];
        if (c == '"') return bytes(Op::Str_, quoted('"'));
        if (c == '\'') {
            const std::string v = quoted('\'');
            if (v.size() != 1) throw fail("a character literal holds exactly one byte");
            op(Op::Chr_);
            raw(static_cast<unsigned char>(v[0]));
            return;
        }
        const std::string w = word();
        if (w[0] == '$') {
            if (w.size() == 1) throw fail("empty name");
            raw(name_pattern(w));
        } else if (w[0] == '#') {
            if (!is_hex6(w.substr(1))) throw fail("patterns are written #XXXXXX");
            const uint32_t pattern = uint32_t(std::stoul(w.substr(1), nullptr, 16));
            if (pattern == kNop || near_instruction(pattern))
                throw fail(w + " is too close to an instruction or blank to be a name");
            raw(pattern);
        } else if (std::isdigit(static_cast<unsigned char>(c)) || c == '.' ||
                   (c == '-' && w.size() > 1)) {
            number(w);
        } else {
            for (const auto& info : kOps) {
                if (w != info.mnemonic) continue;
                if (info.op == Op::Lit_ || info.op == Op::Chr_ || info.op == Op::Str_ ||
                    info.op == Op::Num_)
                    throw fail("write the literal itself instead of '" + w + "'");
                if (info.op == Op::Eof_) throw fail("eof is added automatically");
                return op(info.op);
            }
            throw fail("unknown word '" + w + "' (names start with $)");
        }
    }

    const std::string& s_;
    std::string path_;
    size_t pos_ = 0;
    int line_ = 1;
    std::vector<uint32_t> out_;
    SourceMap map_;
    std::map<std::string, uint32_t> names_;
    std::set<uint32_t> used_;
};

std::string escape(const std::string& data, char quote) {
    std::string out(1, quote);
    for (unsigned char c : data) {
        if (c == '\\' || c == quote) {
            out += '\\';
            out += char(c);
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\t') {
            out += "\\t";
        } else if (c < 32 || c >= 127) {
            char buffer[5];
            std::snprintf(buffer, sizeof buffer, "\\%03o", c);
            out += buffer;
        } else {
            out += char(c);
        }
    }
    return out + quote;
}

}  // namespace

Image assemble(const std::string& source, const std::string& path, const PaintOptions& options,
               SourceMap* map) {
    Assembler assembler(source, path);
    std::vector<uint32_t> program = assembler.run();
    if (map) *map = assembler.map();
    program.push_back(find_op(uint32_t(Op::Eof_))->pattern);
    uint32_t cells = options.cells;
    if (options.picture) cells = std::max(cells, options.picture->side / kCell);
    while (size_t(cells) * cells < program.size()) ++cells;
    if (cells > kMaxCells)
        throw std::runtime_error(path + ": the canvas would exceed 4096x4096 pixels");

    // Each program dreams its own picture.
    uint64_t seed = 14695981039346656037ull;
    for (uint32_t pattern : program) seed = (seed ^ pattern) * 1099511628211ull;
    // The program wraps round again and again until the square is full.
    const size_t length = program.size();
    program.resize(size_t(cells) * cells);
    for (size_t i = length; i < program.size(); ++i) program[i] = program[i - length];

    if (options.picture) return render(program, cells, *options.picture);
    return render(program, cells, dream(cells * kCell, seed ^ options.seed, options.layout));
}

std::string disassemble(const Image& image, const std::string& path) {
    const Canvas canvas(image, path);
    std::string out;
    size_t at = 0;
    const auto room = [&]() {
        if (at >= canvas.count())
            throw std::runtime_error(path + ": canvas ends inside a program (no eof cell)");
    };
    const auto payload = [&]() {
        room();
        return canvas.data(at++);
    };
    int column = 0;
    const auto emit = [&](const std::string& text) {
        if (column > 0 && column + text.size() > 78) {
            out += '\n';
            column = 0;
        }
        if (column > 0) {
            out += ' ';
            ++column;
        }
        out += text;
        column += int(text.size());
    };
    while (true) {
        room();
        const uint32_t token = canvas.token(at++);
        const OpInfo* info = find_op(token);
        if (token == kNop) {
            continue;
        } else if (!info) {
            char buffer[12];
            std::snprintf(buffer, sizeof buffer, "#%06X", token);
            emit(buffer);
        } else if (info->op == Op::Eof_) {
            break;
        } else if (info->op == Op::Lit_) {
            emit(std::to_string(payload()));
        } else if (info->op == Op::Chr_) {
            const uint32_t v = payload();
            if (v > 255) throw std::runtime_error(path + ": character literal out of range");
            emit(escape(std::string(1, char(v)), '\''));
        } else if (info->op == Op::Str_ || info->op == Op::Num_) {
            const uint32_t length = payload();
            std::string data;
            for (uint32_t i = 0; i < length; i += 3) {
                const uint32_t p = payload();
                for (uint32_t j = 0; j < 3 && i + j < length; ++j)
                    data += char((p >> (16 - 8 * j)) & 0xFF);
            }
            // A num literal is written bare; the assembler picks num or lit by
            // value, so a short decimal stored as num normalises to lit.
            emit(info->op == Op::Str_ ? escape(data, '"') : data);
        } else {
            emit(info->mnemonic);
        }
    }
    return out + "\n";
}

}  // namespace pb
