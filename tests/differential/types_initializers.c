#include <stdio.h>
struct p { int x, y, z; };
int global[] = {4, 5, 6};
int main(void) {
    struct p a = {.z = 3, .x = 1};
    int b[6] = {[4] = 40, [1] = 10, 11};
    struct p c[2] = {{1, 2, 3}, {.y = 8}};
    printf("%d\n%d\n%d\n", a.x, a.y, a.z);
    for (int i = 0; i < 6; ++i) printf("%d ", b[i]);
    int zero[3] = {0};
    printf("\n%d\n%d\n%d\n", c[1].y, zero[2], (int)(global[2] + sizeof global));
}
