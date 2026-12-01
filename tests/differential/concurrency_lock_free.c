#include <stdatomic.h>
#include <stdio.h>
int main(void) {
    printf("%d\n", ATOMIC_INT_LOCK_FREE == 2);
    return 0;
}
