#include <stdio.h>
int main(void) {
    int x = 3;
    typeof(x) y = 4;
    typeof(2.5) z = 1.5;
    typeof(x + 1L) w = 7;
    printf("%d\n", y);
    printf("%g\n", z);
    printf("%ld\n", w);
    return 0;
}
