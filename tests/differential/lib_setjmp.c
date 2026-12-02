#include <setjmp.h>
#include <stdio.h>
static jmp_buf env;
int main(void) {
    if (setjmp(env) == 0) {
        printf("first\n");
        longjmp(env, 1);
    }
    printf("back\n");
    return 0;
}
