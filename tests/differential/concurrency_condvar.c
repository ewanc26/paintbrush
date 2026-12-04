#include <stdio.h>
#include <threads.h>
static mtx_t m;
static cnd_t c;
static int ready;
static int worker(void *arg) {
    (void)arg;
    mtx_lock(&m);
    ready = 1;
    cnd_signal(&c);
    mtx_unlock(&m);
    return 0;
}
int main(void) {
    thrd_t t;
    mtx_init(&m, mtx_plain);
    cnd_init(&c);
    thrd_create(&t, worker, NULL);
    mtx_lock(&m);
    while (!ready) cnd_wait(&c, &m);
    mtx_unlock(&m);
    thrd_join(t, NULL);
    printf("%d\n", ready);
    cnd_destroy(&c);
    mtx_destroy(&m);
    return 0;
}
