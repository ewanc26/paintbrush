#include <stdio.h>
int main(void) {
    int n = 27, steps = 0;
    while (n != 1) {
        n = n % 2 ? 3 * n + 1 : n / 2;
        ++steps;
    }
    printf("%d\n", steps);
    int sum = 0;
    for (int i = 1; i <= 100; ++i) sum += i;
    printf("%d\n", sum);
}
