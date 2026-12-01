#include <stdio.h>
_Static_assert(sizeof(int) >= 2, "int is at least two bytes");
int main(void) {
    _Static_assert(sizeof(char) == 1, "a char is one byte");
    printf("%d\n", 1);
    printf("%d\n", 2);
    return 0;
}
