#include <stdio.h>
int main(void) {
    unsigned _BitInt(12) x = 4000;
    _BitInt(8) y = -5;
    printf("%u\n", (unsigned)x);
    printf("%d\n", (int)y);
    return 0;
}
