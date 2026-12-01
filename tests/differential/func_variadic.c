#include <stdarg.h>
#include <stdio.h>
static int sum(int count, ...) {
    va_list ap;
    va_start(ap, count);
    int total = 0;
    for (int i = 0; i < count; i++) total += va_arg(ap, int);
    va_end(ap);
    return total;
}
int main(void) {
    printf("%d\n", sum(3, 10, 20, 30));
    printf("%d\n", sum(0));
    printf("%d\n", sum(2, 7, 8));
    printf("%d\n", 42);
    return 0;
}
