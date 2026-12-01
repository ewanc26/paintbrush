#include <stdio.h>
static int add2(int a, int b) { return a + b; }
static int mul2(int a, int b) { return a * b; }
typedef int (*binary)(int, int);
static int apply(binary f, int x) { return f(x, x); }
static binary choose(int n) { return n ? mul2 : add2; }
int main(void) {
    binary ops[2] = {add2, mul2};
    for (int i = 0; i < 2; ++i) printf("%d\n", ops[i](6, 7));
    printf("%d\n", apply(mul2, 9));
    printf("%d\n", choose(0)(2, 3));
    printf("%d\n", (*add2)(1, 1));
}
