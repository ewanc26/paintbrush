#include <stdio.h>
#include <stdlib.h>
#include <stdnoreturn.h>
noreturn void stop(int code) { exit(code); }
int main(void) {
    printf("%d\n", 7);
    stop(0);
    printf("%d\n", 99);
    return 0;
}
