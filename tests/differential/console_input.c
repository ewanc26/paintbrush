#include <stdio.h>
int main(void) {
    long long n; double d; int c;
    if (scanf("%lld %lf", &n, &d) != 2) return 1;
    printf("%lld\n%g\n", n, d);
    while ((c = getchar()) != EOF) putchar(c);
    puts("1");
}
