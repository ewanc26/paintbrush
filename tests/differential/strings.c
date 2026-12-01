#include <stdio.h>
int main(void) {
    const char *s = "paint";
    char b[] = "brush";
    fputs(s, stdout);
    puts(b);
    b[0] = 'B';
    puts(b);
    printf("%c\n", s[1]);
    int n;
    for (n = 0; s[n]; ++n) {}
    printf("%d\n", n);
    puts("");
    puts("100% %s");
}
