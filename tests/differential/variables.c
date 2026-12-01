#include <stdio.h>
int total;
int main(void) {
    printf("%d\n", total);
    int x = 0;
    x = 5;
    int y = (total = x + 2);
    printf("%d\n%d\n%d\n", x, y, total);
    {
        int x = 100;
        printf("%d\n", x);
    }
    printf("%d\n", x);
    return 3;
}
