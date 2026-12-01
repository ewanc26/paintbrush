#include <stdio.h>
int main(void) { for (int i = -2; i <= 2; ++i) puts(i < 0 ? "neg" : i > 0 ? "pos" : "zero"); }
