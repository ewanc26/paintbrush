/* C11 <threads.h> for platforms that lack it (macOS), built on POSIX threads.
 * Used only as a fallback: the compiler searches it after the system headers.
 * Handles are unsigned long values, so programs can declare them with the
 * ordinary integer types. */
#ifndef PB_COMPAT_THREADS_H
#define PB_COMPAT_THREADS_H

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

#define thread_local _Thread_local

enum { mtx_plain = 0, mtx_recursive = 1, mtx_timed = 2 };
enum { thrd_success = 0, thrd_timedout = 1, thrd_busy = 2, thrd_error = 3, thrd_nomem = 4 };
#define ONCE_FLAG_INIT { 0, PTHREAD_MUTEX_INITIALIZER }

typedef unsigned long thrd_t;
typedef unsigned long mtx_t;
typedef unsigned long cnd_t;
typedef unsigned long tss_t;
typedef int (*thrd_start_t)(void *);
typedef void (*tss_dtor_t)(void *);
typedef struct { int done; pthread_mutex_t mutex; } once_flag;

typedef struct { thrd_start_t fn; void *arg; } pb_thrd_start;

static void *pb_thrd_entry(void *p) {
    pb_thrd_start start = *(pb_thrd_start *)p;
    free(p);
    return (void *)(intptr_t)start.fn(start.arg);
}

static inline int thrd_create(thrd_t *thr, thrd_start_t fn, void *arg) {
    pb_thrd_start *start = malloc(sizeof *start);
    pthread_t id;
    if (!start) return thrd_nomem;
    start->fn = fn;
    start->arg = arg;
    if (pthread_create(&id, NULL, pb_thrd_entry, start) != 0) {
        free(start);
        return thrd_error;
    }
    *thr = (thrd_t)(uintptr_t)id;
    return thrd_success;
}

static inline int thrd_join(thrd_t thr, int *res) {
    void *ret;
    if (pthread_join((pthread_t)(uintptr_t)thr, &ret) != 0) return thrd_error;
    if (res) *res = (int)(intptr_t)ret;
    return thrd_success;
}

static inline int thrd_detach(thrd_t thr) {
    return pthread_detach((pthread_t)(uintptr_t)thr) == 0 ? thrd_success : thrd_error;
}

static inline thrd_t thrd_current(void) { return (thrd_t)(uintptr_t)pthread_self(); }

static inline int thrd_equal(thrd_t a, thrd_t b) { return a == b; }

static inline void thrd_exit(int res) { pthread_exit((void *)(intptr_t)res); }

static inline int thrd_sleep(const struct timespec *dur, struct timespec *rem) {
    return nanosleep(dur, rem) == 0 ? 0 : -1;
}

static inline void thrd_yield(void) { sched_yield(); }

static inline int mtx_init(mtx_t *m, int type) {
    pthread_mutex_t *mutex = malloc(sizeof *mutex);
    pthread_mutexattr_t attr;
    if (!mutex) return thrd_nomem;
    pthread_mutexattr_init(&attr);
    if (type & mtx_recursive) pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(mutex, &attr);
    pthread_mutexattr_destroy(&attr);
    *m = (mtx_t)(uintptr_t)mutex;
    return thrd_success;
}

static inline int mtx_lock(mtx_t *m) {
    return pthread_mutex_lock((pthread_mutex_t *)(uintptr_t)*m) == 0 ? thrd_success : thrd_error;
}

static inline int mtx_trylock(mtx_t *m) {
    int rc = pthread_mutex_trylock((pthread_mutex_t *)(uintptr_t)*m);
    return rc == 0 ? thrd_success : rc == EBUSY ? thrd_busy : thrd_error;
}

static inline int mtx_unlock(mtx_t *m) {
    return pthread_mutex_unlock((pthread_mutex_t *)(uintptr_t)*m) == 0 ? thrd_success : thrd_error;
}

static inline void mtx_destroy(mtx_t *m) {
    pthread_mutex_destroy((pthread_mutex_t *)(uintptr_t)*m);
    free((void *)(uintptr_t)*m);
}

static inline int cnd_init(cnd_t *c) {
    pthread_cond_t *cond = malloc(sizeof *cond);
    if (!cond) return thrd_nomem;
    pthread_cond_init(cond, NULL);
    *c = (cnd_t)(uintptr_t)cond;
    return thrd_success;
}

static inline int cnd_signal(cnd_t *c) {
    return pthread_cond_signal((pthread_cond_t *)(uintptr_t)*c) == 0 ? thrd_success : thrd_error;
}

static inline int cnd_broadcast(cnd_t *c) {
    return pthread_cond_broadcast((pthread_cond_t *)(uintptr_t)*c) == 0 ? thrd_success : thrd_error;
}

static inline int cnd_wait(cnd_t *c, mtx_t *m) {
    return pthread_cond_wait((pthread_cond_t *)(uintptr_t)*c, (pthread_mutex_t *)(uintptr_t)*m) == 0
               ? thrd_success : thrd_error;
}

static inline void cnd_destroy(cnd_t *c) {
    pthread_cond_destroy((pthread_cond_t *)(uintptr_t)*c);
    free((void *)(uintptr_t)*c);
}

static inline void call_once(once_flag *flag, void (*fn)(void)) {
    pthread_mutex_lock(&flag->mutex);
    if (!flag->done) {
        fn();
        flag->done = 1;
    }
    pthread_mutex_unlock(&flag->mutex);
}

static inline int tss_create(tss_t *key, tss_dtor_t dtor) {
    pthread_key_t k;
    if (pthread_key_create(&k, dtor) != 0) return thrd_error;
    *key = (tss_t)k;
    return thrd_success;
}

static inline void *tss_get(tss_t key) { return pthread_getspecific((pthread_key_t)key); }

static inline int tss_set(tss_t key, void *val) {
    return pthread_setspecific((pthread_key_t)key, val) == 0 ? thrd_success : thrd_error;
}

static inline void tss_delete(tss_t key) { pthread_key_delete((pthread_key_t)key); }

#endif
