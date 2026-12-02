#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>
static int data;
static atomic_int ready;
static int writer(void *arg) {
    (void)arg;
    data = 42;
    atomic_store_explicit(&ready, 1, memory_order_release);
    return 0;
}
int main(void) {
    thrd_t t;
    thrd_create(&t, writer, NULL);
    while (atomic_load_explicit(&ready, memory_order_acquire) == 0) {}
    printf("%d\n", data);
    thrd_join(t, NULL);
    return 0;
}
