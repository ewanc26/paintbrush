#include <stdbool.h>
#include <stdio.h>
static bool is_odd(int n);
static bool is_even(int n) { return n == 0 ? true : is_odd(n - 1); }
static bool is_odd(int n) { return n == 0 ? false : is_even(n - 1); }
static long long fact(int n) { return n <= 1 ? 1LL : n * fact(n - 1); }
int main(void) {
    printf("%lld\n", fact(15));
    printf("%d\n", is_even(10));
}
