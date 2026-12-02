#include <stdint.h>
#include <stdio.h>
int main(void) {
    uint8_t a = 250;
    a += 10;
    int32_t b = -7;
    int64_t c = 1;
    c <<= 40;
    printf("%d\n", (int)a);
    printf("%d\n", (int)b);
    printf("%lld\n", (long long)c);
    printf("%d\n", (int)sizeof(uint16_t));
    return 0;
}
