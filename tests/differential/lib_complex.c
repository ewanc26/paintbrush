#include <complex.h>
#include <stdio.h>
int main(void) {
    double _Complex z = 2.5;
    printf("%g\n", cimag(z));
    printf("%g\n", cabs(z));
    return 0;
}
