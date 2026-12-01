#include <stdio.h>
int main(void) {
    float f = 0.1f; double d = 0.1; long double l = 2.5L;
    printf("%g\n%g\n%d\n%g\n%Lg\n%g\n", f, d, (double)f == d, 7.0 / 2, l * 4, 1e100);
}
