#include <stdio.h>
typedef long score;
typedef score scores[3];
typedef int (*unary)(int);
static int twice(int x) { return x * 2; }
int main(void) {
    scores s = {1, 2, 3};
    unary f = twice;
    printf("%ld\n%d\n%d\n", s[0] + s[2], f(21), (int)sizeof s);
}
