// PS4: no se pueden abrir otros programas ni cambiar prioridades al estilo Linux. Estas versiones avisan que no se
// puede en vez de pedirle a la consola funciones que no corresponden. Autor: MXV9
#include <errno.h>
#include <pthread.h>
#include <spawn.h>
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
static int no(void) { errno = ENOSYS; return -1; }
pid_t fork(void) { return no(); } pid_t vfork(void) { return no(); } int execve(const char *p, char *const a[], char *const e[]) { (void)p; (void)a; (void)e; return no(); }
int execvp(const char *p, char *const a[]) { (void)p; (void)a; return no(); } int execlp(const char *p, const char *a, ...) { (void)p; (void)a; return no(); }
pid_t waitpid(pid_t p, int *s, int o) { (void)p; (void)s; (void)o; return no(); }
int posix_spawn(pid_t *restrict p, const char *restrict f, const posix_spawn_file_actions_t *a, const posix_spawnattr_t *restrict t, char *const v[restrict], char *const e[restrict]) { (void)p; (void)f; (void)a; (void)t; (void)v; (void)e; return ENOSYS; }
int system(const char *c) { return c ? no() : 0; } FILE *popen(const char *c, const char *m) { (void)c; (void)m; no(); return 0; } int pclose(FILE *f) { (void)f; return no(); }
struct itimerval; int setitimer(int w, const struct itimerval *restrict a, struct itimerval *restrict b) { (void)w; (void)a; (void)b; return no(); }
int pthread_cancel(pthread_t t) { (void)t; return ENOSYS; } int pthread_setcancelstate(int s, int *o) { (void)s; if (o) *o = 0; return 0; } int pthread_setcanceltype(int s, int *o) { (void)s; if (o) *o = 0; return 0; } void pthread_testcancel(void) {}
int pthread_getconcurrency(void) { return 0; } int pthread_setconcurrency(int n) { (void)n; return 0; }
struct sched_param; int pthread_setschedparam(pthread_t t, int p, const struct sched_param *s) { (void)t; (void)p; (void)s; return 0; }
// pthread_once de la consola espera un objeto mas grande que el del SDK.
extern int sceKernelUsleep(unsigned);
int __wrap_pthread_once(volatile int *o, void (*f)(void)) {
    int z = 0; if (__atomic_load_n(o, __ATOMIC_ACQUIRE) == 1) return 0;
    if (__atomic_compare_exchange_n(o, &z, 2, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) { f(); __atomic_store_n(o, 1, __ATOMIC_RELEASE); return 0; }
    while (__atomic_load_n(o, __ATOMIC_ACQUIRE) != 1) sceKernelUsleep(20);
    return 0;
}
