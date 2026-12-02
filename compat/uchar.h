/* C11 <uchar.h> fallback. Used only where the system lacks <uchar.h>.
 * Encoding is complete for valid code points. Decoding handles one code
 * point per call and does not combine UTF-16 surrogate pairs across calls. */
#ifndef PB_COMPAT_UCHAR_H
#define PB_COMPAT_UCHAR_H

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <wchar.h>

typedef uint_least16_t char16_t;
typedef uint_least32_t char32_t;

static inline size_t pb_encode_utf8(char *s, uint32_t cp) {
    if (cp < 0x80) { s[0] = (char)cp; return 1; }
    if (cp < 0x800) { s[0] = (char)(0xC0 | (cp >> 6)); s[1] = (char)(0x80 | (cp & 0x3F)); return 2; }
    if (cp < 0x10000) {
        s[0] = (char)(0xE0 | (cp >> 12)); s[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        s[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    s[0] = (char)(0xF0 | (cp >> 18)); s[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    s[2] = (char)(0x80 | ((cp >> 6) & 0x3F)); s[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
}

static inline size_t pb_decode_utf8(const char *s, size_t n, uint32_t *out) {
    const unsigned char *u = (const unsigned char *)s;
    unsigned len, i;
    uint32_t cp;
    if (n == 0) return (size_t)-2;
    if (u[0] < 0x80) { *out = u[0]; return 1; }
    if ((u[0] & 0xE0) == 0xC0) { len = 2; cp = u[0] & 0x1F; }
    else if ((u[0] & 0xF0) == 0xE0) { len = 3; cp = u[0] & 0x0F; }
    else if ((u[0] & 0xF8) == 0xF0) { len = 4; cp = u[0] & 0x07; }
    else { errno = EILSEQ; return (size_t)-1; }
    if (n < len) return (size_t)-2;
    for (i = 1; i < len; i++) {
        if ((u[i] & 0xC0) != 0x80) { errno = EILSEQ; return (size_t)-1; }
        cp = (cp << 6) | (u[i] & 0x3F);
    }
    *out = cp;
    return len;
}

static inline size_t mbrtoc16(char16_t *pc16, const char *s, size_t n, mbstate_t *ps) {
    uint32_t cp;
    size_t used;
    (void)ps;
    if (s == NULL) return 0;
    used = pb_decode_utf8(s, n, &cp);
    if (used == (size_t)-1 || used == (size_t)-2) return used;
    if (cp > 0xFFFF) { errno = EILSEQ; return (size_t)-1; }
    if (pc16) *pc16 = (char16_t)cp;
    return cp == 0 ? 0 : used;
}

static inline size_t c16rtomb(char *s, char16_t c16, mbstate_t *ps) {
    (void)ps;
    if (c16 >= 0xD800 && c16 <= 0xDFFF) { errno = EILSEQ; return (size_t)-1; }
    return pb_encode_utf8(s, c16);
}

static inline size_t mbrtoc32(char32_t *pc32, const char *s, size_t n, mbstate_t *ps) {
    uint32_t cp;
    size_t used;
    (void)ps;
    if (s == NULL) return 0;
    used = pb_decode_utf8(s, n, &cp);
    if (used == (size_t)-1 || used == (size_t)-2) return used;
    if (pc32) *pc32 = (char32_t)cp;
    return cp == 0 ? 0 : used;
}

static inline size_t c32rtomb(char *s, char32_t c32, mbstate_t *ps) {
    (void)ps;
    if (c32 > 0x10FFFF || (c32 >= 0xD800 && c32 <= 0xDFFF)) { errno = EILSEQ; return (size_t)-1; }
    return pb_encode_utf8(s, c32);
}

#endif
