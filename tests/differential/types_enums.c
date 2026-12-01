#include <stdio.h>
enum colour { RED, GREEN = 5, BLUE };
int main(void) {
    enum colour c = BLUE;
    printf("%d\n%d\n%d\n%d\n", RED, GREEN, (int)c, (int)c - GREEN);
}
