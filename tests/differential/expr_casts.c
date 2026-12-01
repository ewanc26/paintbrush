#include <stdbool.h>
#include <stdio.h>
int main(void) {
    printf("%d\n%d\n", (int)3.9, (int)-3.9);
    printf("%g\n", (double)7 / 2);
    printf("%d\n", (unsigned char)-1);
    printf("%g\n", (float)16777217);
    printf("%c\n", (char)90);
    double d = 2.5;
    void *v = &d;
    printf("%g\n", *(double *)v);
    printf("%d\n", (bool)42);
}
