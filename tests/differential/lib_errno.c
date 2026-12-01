#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
int main(void) {
    errno = 0;
    strtol("99999999999999999999999", NULL, 10);
    printf("%d\n", errno == ERANGE);
    printf("%d\n", errno);
    return 0;
}
