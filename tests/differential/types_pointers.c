#include <stdio.h>
int g; int *gp;
static void swap(int *a, int *b) { int t = *a; *a = *b; *b = t; }
int main(void) {
    int x = 1, y = 2;
    swap(&x, &y);
    printf("%d\n%d\n", x, y);
    int a[5] = {10, 20, 30, 40, 50};
    int *p = a; ++p;
    printf("%d\n%d\n%d\n", *p, *(p + 2), (int)((p + 3) - p));
    gp = &g; *gp = 9; printf("%d\n", g);
    int **pp = &p; printf("%d\n", **pp);
    const int *pc = &x; int *const cp = &y; *cp = 77;
    printf("%d\n%d\n%d\n", *pc, y, gp == NULL);
}
