#include <stdio.h>
#include "../fixtures/modules/math.c"
int main(void) {
    printf("%d\n", twice(21));
    printf("%d\n", sum_pair((struct pair){3, 4}));
    return 0;
}
