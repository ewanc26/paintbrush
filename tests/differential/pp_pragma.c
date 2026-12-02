#include <stdio.h>
#pragma STDC FP_CONTRACT OFF
int main(void) {
    double x = 0.5;
    printf("%g\n", x * 4.0 + 1.0);
    return 0;
}
