#include <stdio.h>
#include <stdlib.h>
static inline int twice(int x) { return 2 * x; }
_Noreturn void stop(int code) { exit(code); }
int main(void) {
    printf("%d\n", twice(21));
    stop(0);
    printf("%d\n", 99);
    return 0;
}
