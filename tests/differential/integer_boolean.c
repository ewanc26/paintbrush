#include <stdbool.h>
#include <stdio.h>
static bool noisy(void) { puts("no"); return true; }
#define P(e) printf("%d\n", (e))
int main(void) {
    bool t = true, f = (bool)0;
    P(t); P(f); P(t && f); P(t || f); P(!f);
    P(-7 / 2); P(-7 % 2); P(t + t);
    P(false && noisy());
    P(true || noisy());
}
