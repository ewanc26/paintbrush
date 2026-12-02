#include <stdio.h>
constexpr int limit = 3;
int main(void) {
    constexpr int twice = limit * 2;
    printf("%d\n", limit);
    printf("%d\n", twice);
    return 0;
}
