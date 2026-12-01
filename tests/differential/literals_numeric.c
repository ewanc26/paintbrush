#include <stdio.h>
int main(void) {
    printf("%d\n%d\n%d\n", 0x1F, 0b101, 017);
    printf("%u\n%ld\n%llu\n", 42u, 42L, 42ULL);
    printf("%d\n%d\n%d\n", 16777215, 16777216, -7);
    printf("%g\n%g\n%g\n%g\n", 1.5e3, .25, 2.f, 0x1p4);
}
