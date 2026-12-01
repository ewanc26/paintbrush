#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include "ffi_user_helper.c"
int main(void) { printf("%g\n%g\n%g\n%c\n", hypot(3, 4), cbrt(8), scalek(3, 4), toupper('q')); }
