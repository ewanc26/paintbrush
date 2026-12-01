#include <stdio.h>
int main(void) {
    printf("%d\n", _Generic(5, int: 10, double: 20, default: 30));
    printf("%d\n", _Generic(2.5, int: 10, double: 20, default: 30));
    printf("%d\n", _Generic((char)1, int: 10, default: 30));
    printf("%d\n", _Generic(1L, int: 10, long: 40, default: 30));
    return 0;
}
