#include <stdio.h>
#define FEATURE
int main(void) {
#ifdef MISSING
    printf("%d\n", 1);
#elifdef FEATURE
    printf("%d\n", 2);
#else
    printf("%d\n", 3);
#endif
    return 0;
}
