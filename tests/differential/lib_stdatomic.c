#include <stdatomic.h>
#include <stdio.h>
int main(void) {
    atomic_int counter = 0;
    atomic_fetch_add(&counter, 5);
    printf("%d\n", (int)counter);
    return 0;
}
