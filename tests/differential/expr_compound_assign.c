#include <stdio.h>
#define P printf("%d\n", x)
int main(void) {
    int x = 100;
    x += 5; P; x -= 1; P; x *= 3; P; x /= 4; P; x %= 50; P;
    x <<= 4; P; x >>= 2; P; x &= 60; P; x |= 3; P; x ^= 255; P;
}
