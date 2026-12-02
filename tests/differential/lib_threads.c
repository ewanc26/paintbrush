#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>
static atomic_int counter;
static int worker(void *arg) {
    (void)arg;
    for (int i = 0; i < 1000; i++) atomic_fetch_add(&counter, 1);
    return 0;
}
int main(void) {
    thrd_t a, b;
    thrd_create(&a, worker, NULL);
    thrd_create(&b, worker, NULL);
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    printf("%d\n", (int)counter);
    return 0;
}
