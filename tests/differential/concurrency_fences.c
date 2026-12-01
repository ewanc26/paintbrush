#include <stdatomic.h>
#include <stdio.h>
int main(void) {
    atomic_thread_fence(memory_order_seq_cst);
    printf("%d\n", 1);
    return 0;
}
