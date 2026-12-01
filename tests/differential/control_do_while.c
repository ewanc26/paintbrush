#include <stdio.h>
int main(void) {
    int i = 10; do { printf("%d\n", i); ++i; } while (i < 3);
    i = 0; do printf("%d\n", i); while (++i < 3);
}
