#include <stdio.h>
int main(void) {
    _Atomic int counter = 0;
    counter++;
    counter += 4;
    printf("%d\n", (int)counter);
    _Atomic int *p = &counter;
    *p = 9;
    printf("%d\n", (int)counter);
    return 0;
}
