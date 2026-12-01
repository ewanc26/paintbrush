#include <stdio.h>
static int calls; const int limit = 3;
static int next(void) { static int n; ++calls; return ++n; }
int main(void) {
    while (next() < limit) {}
    printf("%d\n", calls);
    printf("%d\n", next());
    const int t[2] = {5, 6};
    printf("%d\n", t[1]);
}
