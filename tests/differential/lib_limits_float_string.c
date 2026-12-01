#include <assert.h>
#include <float.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    printf("%d\n", INT_MAX);
    printf("%g\n", DBL_EPSILON);
    printf("%zu\n", strlen("hello"));
    assert(1);
    puts("ok");
    return 0;
}
