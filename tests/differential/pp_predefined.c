#include <stdio.h>
int main(void) {
    printf("%d\n", __STDC__);
    printf("%ld\n", (long)__STDC_VERSION__);
    return 0;
}
