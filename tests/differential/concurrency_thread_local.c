#include <stdio.h>
#include <threads.h>
static thread_local int count = 5;
static int worker(void *arg) {
    (void)arg;
    for (int i = 0; i < 1000; i++) ++count;
    return count;
}
int main(void) {
    thrd_t a, b;
    int ra = 0, rb = 0;
    thrd_create(&a, worker, NULL);
    thrd_create(&b, worker, NULL);
    thrd_join(a, &ra);
    thrd_join(b, &rb);
    printf("%d\n", ra + rb);
    printf("%d\n", count);
    return 0;
}
