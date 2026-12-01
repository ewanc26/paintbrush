#include <stdio.h>
struct flags { unsigned a : 3; unsigned b : 5; int c : 4; };
int main(void) {
    struct flags f = {0};
    f.a = 9;
    printf("%u\n", f.a);
    f.b = 31;
    printf("%u\n", f.b);
    f.c = -3;
    printf("%d\n", f.c);
    return 0;
}
