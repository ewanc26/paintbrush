#include <fenv.h>
#include <stdio.h>
int main(void) {
    printf("%d\n", fegetround() == FE_TONEAREST);
    return 0;
}
