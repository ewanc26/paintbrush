#include <inttypes.h>
#include <stdio.h>
int main(void) {
    printf("%jd\n", imaxabs((intmax_t)-5));
    return 0;
}
