#include <stdio.h>
int main(void) {
    int a[2 + 3];
    printf("%d\n", (int)(sizeof a / sizeof a[0]));
    return 0;
}
