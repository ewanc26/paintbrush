#include <stdint.h>
#include <stdio.h>
static _Alignas(64) int table[4];
int main(void) {
    _Alignas(32) char buffer[16];
    printf("%zu\n", _Alignof(double));
    printf("%zu\n", _Alignof(char));
    printf("%d\n", (uintptr_t)buffer % 32 == 0);
    printf("%d\n", (uintptr_t)table % 64 == 0);
    printf("%zu\n", _Alignof(int));
    return 0;
}
