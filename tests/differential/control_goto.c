#include <stdio.h>
int main(void) {
    int i = 0;
top:
    printf("%d\n", i);
    if (++i < 4) goto top;
    for (;;) {
        for (;;) goto out;
    }
out:
    puts("out");
}
