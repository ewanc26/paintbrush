#include <complex.h>
#include <stdio.h>
int main(void) {
    double _Complex z = 2.0;
    z = z * 2.0;
    printf("%g\n", creal(z));
    return 0;
}
