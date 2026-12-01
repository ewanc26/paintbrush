#pragma once
#include <cstdint>
#include <iterator>

namespace pb {

// A decoded token is either a name (its 24-bit pattern) or an Op, which is
// numbered above every pattern. A blank cell (pattern 0) is nop.
inline constexpr uint32_t kOpBase = 0x1000000;
inline constexpr uint32_t kNop = 0;

enum class Op : uint32_t {
    Base_ = kOpBase - 1,
#define OP(id, mnemonic, pattern) id,
#include "opcodes.def"
#undef OP
};

struct OpInfo {
    Op op;
    const char* mnemonic;
    uint32_t pattern;
};

inline constexpr OpInfo kOps[] = {
#define OP(id, mnemonic, pattern) {Op::id, mnemonic, pattern},
#include "opcodes.def"
#undef OP
};

// The instruction a token denotes, or null if it is a name or nop.
inline const OpInfo* find_op(uint32_t token) {
    return token >= kOpBase && token - kOpBase < std::size(kOps) ? &kOps[token - kOpBase] : nullptr;
}

}  // namespace pb
