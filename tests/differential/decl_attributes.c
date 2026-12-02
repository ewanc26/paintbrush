#include <stdio.h>
[[maybe_unused]] static int hidden = 1;
int main(void) {
    [[maybe_unused]] int x = 4;
    printf("%d\n", x);
    return 0;
}
