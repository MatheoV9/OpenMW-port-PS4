// PS4: funciones que faltan en el SDK. Autor: MXV9
int __cxa_thread_atexit_impl(void (*)(void *), void *, void *);
int __cxa_thread_atexit(void (*d)(void *), void *o, void *h) { return __cxa_thread_atexit_impl(d, o, h); }
// LuaJIT va sin FFI (la consola no deja generar codigo): el modulo existe pero vacio.
struct lua_State; void lua_createtable(struct lua_State *, int, int);
int luaopen_ffi(struct lua_State *L) { lua_createtable(L, 0, 0); return 1; }
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <unistd.h>
extern unsigned long sceKernelGetProcessTime(void);
int getentropy(void *buf, size_t n) {
    if (n > 256) { errno = EIO; return -1; }
    char *p = buf; int f = open("/dev/urandom", O_RDONLY);
    if (f >= 0) { while (n) { ssize_t r = read(f, p, n); if (r <= 0) break; p += r; n -= (size_t)r; } close(f); }
    // Si la consola no deja leer /dev/urandom: mezcla de relojes. Alcanza para un juego, no para claves.
    static unsigned long s; unsigned long x = s ^ __builtin_ia32_rdtsc() ^ (sceKernelGetProcessTime() << 32) ^ (unsigned long)buf;
    while (n) { x += 0x9E3779B97F4A7C15ul; unsigned long z = x; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ul; z = (z ^ (z >> 27)) * 0x94D049BB133111EBul; *p++ = (char)((z ^ (z >> 31)) >> 24); n--; }
    s = x; return 0;
}
// Los hilos de la PS4 nacen con una pila muy chica y sacada de la memoria que usa Piglet.
// Aca reciben al menos 1 MiB tomado de la memoria del programa.
#include <pthread.h>
#include <stdio.h>
#include <sys/mman.h>
void PS4_ActivarCandados(void);
int __real_pthread_join(pthread_t, void **); int __real_pthread_detach(pthread_t);
// Al terminar un hilo se devuelve su pila; antes quedaba ocupada para siempre.
static struct { pthread_t t; void *p; size_t n; } P[128]; static volatile int cp;
static void anota(pthread_t t, void *p, size_t n) { while (__atomic_exchange_n(&cp, 1, __ATOMIC_ACQUIRE)) __builtin_ia32_pause(); for (int i = 0; i < 128; i++) if (!P[i].p) { P[i].t = t; P[i].n = n; P[i].p = p; break; } __atomic_store_n(&cp, 0, __ATOMIC_RELEASE); }
static void *saca(pthread_t t, size_t *n) { void *p = 0; while (__atomic_exchange_n(&cp, 1, __ATOMIC_ACQUIRE)) __builtin_ia32_pause(); for (int i = 0; i < 128; i++) if (P[i].p && P[i].t == t) { p = P[i].p; *n = P[i].n; P[i].p = 0; break; } __atomic_store_n(&cp, 0, __ATOMIC_RELEASE); return p; }
int __wrap_pthread_join(pthread_t t, void **v) { const int r = __real_pthread_join(t, v); if (r == 0) { size_t n; void *p = saca(t, &n); if (p) munmap(p, n); } return r; }
int __wrap_pthread_detach(pthread_t t) { size_t n; saca(t, &n); return __real_pthread_detach(t); }
int __real_pthread_create(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);
int pthread_attr_getstacksize(const pthread_attr_t *, size_t *);
int pthread_attr_setstack(pthread_attr_t *, void *, size_t);
int __wrap_pthread_create(pthread_t *t, const pthread_attr_t *given, void *(*fn)(void *), void *arg) {
    PS4_ActivarCandados(); // desde el primer hilo, malloc y fopen usan candados
    pthread_attr_t mine, *a = &mine; size_t size = 0; int own = given == 0;
    if (own) { if (pthread_attr_init(&mine)) return __real_pthread_create(t, given, fn, arg); } else a = (pthread_attr_t *)given;
    pthread_attr_getstacksize(a, &size);
    if (size < 1024 * 1024) size = 1024 * 1024;
    size = (size + 0x3FFF) & ~(size_t)0x3FFF;
    void *stack = mmap(0, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    int r = -1;
    if (stack != MAP_FAILED && pthread_attr_setstack(a, stack, size) == 0) { r = __real_pthread_create(t, a, fn, arg); if (r == 0) anota(*t, stack, size); }
    if (r != 0) {
        printf("[PS4] hilo con pila propia de %zu KiB: error %d, pruebo la normal\n", size >> 10, r);
        if (stack != MAP_FAILED) munmap(stack, size);
        pthread_attr_t plain; pthread_attr_init(&plain); pthread_attr_setstacksize(&plain, size);
        r = __real_pthread_create(t, &plain, fn, arg); pthread_attr_destroy(&plain);
    }
    if (own) pthread_attr_destroy(&mine);
    return r;
}
