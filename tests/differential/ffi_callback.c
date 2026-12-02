#include <stdio.h>
#include <stdlib.h>

static int descending(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return x > y ? -1 : x < y ? 1 : 0;
}

int main(void) {
    int v[] = {3, 1, 4, 1, 5};
    qsort(v, 5, sizeof(int), descending);
    for (int i = 0; i < 5; i++) printf("%d\n", v[i]);
    return 0;
}
