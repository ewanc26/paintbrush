#include <stdio.h>
int main(void) {
    int n = 4;
    int a[n];
    for (int i = 0; i < n; ++i) a[i] = i * i;
    printf("%d\n", a[3]);
    printf("%d\n", (int)(sizeof a / sizeof a[0]));
    return 0;
}
