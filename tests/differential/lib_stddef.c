#include <stddef.h>
#include <stdio.h>
int main(void) {
    void *p = NULL;
    printf("%d\n", p == NULL);
    printf("%zu\n", sizeof(size_t));
    return 0;
}
