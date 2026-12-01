#include <stdio.h>
struct pt { int x, y; };
static int sum(struct pt p) { return p.x + p.y; }
int main(void) {
    printf("%d\n", sum((struct pt){3, 4}));
    int *a = (int[]){5, 6, 7};
    printf("%d\n", ((int[]){5, 6, 7})[2]);
    printf("%d\n", a[1]);
    return 0;
}
