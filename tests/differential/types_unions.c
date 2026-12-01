#include <stdio.h>
union word { unsigned all; unsigned char b[4]; };
int main(void) {
    union word w = {0};
    w.all = 0x01010101u; printf("%d\n", w.b[2]);
    w.b[0] = w.b[1] = w.b[2] = w.b[3] = 0;
    printf("%u\n%d\n", w.all, (int)sizeof(union word));
}
