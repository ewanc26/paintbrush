#include <stdio.h>
#include <uchar.h>
int main(void) {
    char s[8];
    size_t n = c16rtomb(s, 65, NULL);
    printf("%zu\n", n);
    printf("%d\n", (int)s[0]);
    return 0;
}
