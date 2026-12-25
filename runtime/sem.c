// PS4: semaforos hechos con mutex y condicion; los de musl dependen de ksem, que la consola no garantiza. Autor: MXV9
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
#include <time.h>
typedef struct { pthread_mutex_t m; pthread_cond_t c; unsigned n; } Sem;
#define S(s) (*(Sem **)(void *)(s))
static int bad(void) { errno = EINVAL; return -1; }
int sem_init(sem_t *s, int shared, unsigned value) {
    (void)shared; if (value > INT_MAX) return bad();
    Sem *p = malloc(sizeof *p); if (!p) { errno = ENOSPC; return -1; }
    pthread_mutex_init(&p->m, 0); pthread_cond_init(&p->c, 0); p->n = value; S(s) = p; return 0;
}
int sem_destroy(sem_t *s) { Sem *p = S(s); if (!p) return bad(); pthread_cond_destroy(&p->c); pthread_mutex_destroy(&p->m); free(p); S(s) = 0; return 0; }
int sem_post(sem_t *s) { Sem *p = S(s); if (!p) return bad(); pthread_mutex_lock(&p->m); ++p->n; pthread_cond_signal(&p->c); pthread_mutex_unlock(&p->m); return 0; }
int sem_wait(sem_t *s) { Sem *p = S(s); if (!p) return bad(); pthread_mutex_lock(&p->m); while (!p->n) pthread_cond_wait(&p->c, &p->m); --p->n; pthread_mutex_unlock(&p->m); return 0; }
int sem_trywait(sem_t *s) { Sem *p = S(s); if (!p) return bad(); pthread_mutex_lock(&p->m); int ok = p->n > 0; if (ok) --p->n; pthread_mutex_unlock(&p->m); if (!ok) { errno = EAGAIN; return -1; } return 0; }
int sem_timedwait(sem_t *restrict s, const struct timespec *restrict t) {
    Sem *p = S(s); if (!p) return bad(); int r = 0; pthread_mutex_lock(&p->m);
    while (!p->n && r == 0) r = pthread_cond_timedwait(&p->c, &p->m, t);
    int ok = p->n > 0; if (ok) --p->n; pthread_mutex_unlock(&p->m); if (!ok) { errno = r; return -1; } return 0;
}
int sem_getvalue(sem_t *restrict s, int *restrict v) { Sem *p = S(s); if (!p) return bad(); pthread_mutex_lock(&p->m); *v = (int)p->n; pthread_mutex_unlock(&p->m); return 0; }
