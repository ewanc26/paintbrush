#include <stdio.h>
#define P(e) printf("%d\n", (e))
int main(void) { int x = 5; P(x++); P(x); P(++x); P(x--); P(x); P(--x); }
