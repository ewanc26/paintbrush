#include <stdalign.h>
#include <stdio.h>
int main(void) {
    alignas(16) char buffer[8];
    printf("%zu\n", alignof(double));
    printf("%d\n", (unsigned long)buffer % 16 == 0);
    return 0;
}
