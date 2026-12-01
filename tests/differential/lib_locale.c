#include <locale.h>
#include <stdio.h>
int main(void) {
    printf("%d\n", setlocale(LC_ALL, "C") != NULL);
    return 0;
}
