#include <stdio.h>
#include <wctype.h>
int main(void) {
    printf("%d\n", iswdigit(L'5') != 0);
    printf("%d\n", iswdigit(L'x') != 0);
    return 0;
}
