#include <stdio.h>
static void hello(void) { puts("hello"); }
static double mix(int a, double b) { return a + b; }
static int later(int x);
static int forward(void) { return later(20); }
static int later(int x) { return x + 1; }
int main(void) {
    hello();
    printf("%g\n", mix(2, 0.5));
    printf("%d\n", forward());
    return 0;
}
