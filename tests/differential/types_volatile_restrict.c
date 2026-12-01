#include <stdio.h>
static volatile int ticks;
static void copy(int *restrict dst, const int *restrict src) { *dst = *src; }
int main(void) {
    ticks = 3;
    ++ticks;
    printf("%d\n", ticks);
    int a = 5, b = 0;
    copy(&b, &a);
    printf("%d\n", b);
    volatile int v = 7;
    printf("%d\n", v);
    return 0;
}
