#include <stdio.h>
int main(void) {
    int x = 5;
    int *p = nullptr;
    int *q = &x;
    printf("%d\n", p == nullptr);
    printf("%d\n", q == nullptr);
    printf("%d\n", *q);
    return 0;
}
