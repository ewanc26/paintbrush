#include <stdio.h>
int main(void) {
    int a, b;
    printf("%d\n", (a = 3, a + 4));
    for (a = 0, b = 10; a < b; ++a, --b) {}
    printf("%d\n%d\n", a, b);
}
