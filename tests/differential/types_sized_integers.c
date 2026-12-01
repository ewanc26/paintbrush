#include <stdio.h>
int main(void) {
    signed char sc = (signed char)200;
    unsigned char uc = (unsigned char)300;
    short s = (short)70000;
    unsigned short us = (unsigned short)-1;
    unsigned u = (unsigned)-1;
    long long ll = 9000000000000LL;
    unsigned long long ull = 18446744073709551615ULL;
    printf("%d\n%d\n%d\n%u\n%u\n", sc, uc, s, us, u);
    printf("123456789\n77\n%lld\n%llu\n%u\n", ll, ull, u + 2);
}
