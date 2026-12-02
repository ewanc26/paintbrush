#include <limits.h>
#include <stdckdint.h>
#include <stdio.h>
int main(void) {
    int r = 0;
    _Bool overflow = ckd_add(&r, 2, 3);
    printf("%d\n", (int)overflow);
    printf("%d\n", r);
    overflow = ckd_add(&r, INT_MAX, 1);
    printf("%d\n", (int)overflow);
    return 0;
}
