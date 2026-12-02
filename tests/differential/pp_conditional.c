#include <stdio.h>
#define LEVEL 2
int main(void) {
#if LEVEL > 1
    printf("%d\n", 1);
#else
    printf("%d\n", 0);
#endif
    return 0;
}
