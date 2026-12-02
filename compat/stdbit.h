/* C23 <stdbit.h> fallback. Used only where the system lacks <stdbit.h>.
 * Every macro accepts any unsigned integer type and works on its width. */
#ifndef PB_COMPAT_STDBIT_H
#define PB_COMPAT_STDBIT_H

#include <limits.h>
#include <stdint.h>

#define __STDC_VERSION_STDBIT_H__ 202311L
#define __STDC_ENDIAN_LITTLE__ 1
#define __STDC_ENDIAN_BIG__ 0
#define __STDC_ENDIAN_NATIVE__ 1

static inline unsigned pb_bit_length(uintmax_t x) {
    unsigned n = 0;
    while (x) { n++; x >>= 1; }
    return n;
}

static inline unsigned pb_popcount(uintmax_t x) {
    unsigned n = 0;
    for (; x; x &= x - 1) n++;
    return n;
}

static inline unsigned pb_trailing_zeros(uintmax_t x, unsigned width) {
    unsigned n = 0;
    if (x == 0) return width;
    while (!(x & 1)) { n++; x >>= 1; }
    return n;
}

#define stdc_count_ones(x) ((unsigned)pb_popcount((uintmax_t)(x)))
#define stdc_count_zeros(x) ((unsigned)(sizeof(x) * CHAR_BIT - pb_popcount((uintmax_t)(x))))
#define stdc_leading_zeros(x) ((unsigned)(sizeof(x) * CHAR_BIT - pb_bit_length((uintmax_t)(x))))
#define stdc_leading_ones(x) stdc_leading_zeros((__typeof__(x))~(x))
#define stdc_trailing_zeros(x) (pb_trailing_zeros((uintmax_t)(x), (unsigned)(sizeof(x) * CHAR_BIT)))
#define stdc_trailing_ones(x) stdc_trailing_zeros((__typeof__(x))~(x))
#define stdc_bit_width(x) ((unsigned)pb_bit_length((uintmax_t)(x)))
#define stdc_has_single_bit(x) ((_Bool)((x) != 0 && ((x) & ((x) - 1)) == 0))
#define stdc_bit_floor(x) ((x) == 0 ? (__typeof__(x))0 : (__typeof__(x))((__typeof__(x))1 << (pb_bit_length((uintmax_t)(x)) - 1)))
#define stdc_bit_ceil(x) ((x) <= 1 ? (__typeof__(x))1 : (__typeof__(x))((__typeof__(x))1 << pb_bit_length((uintmax_t)((x) - 1))))

#endif
