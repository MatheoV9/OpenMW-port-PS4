// PS4: la libc de OpenOrbis (musl) solo usa sus candados si ella misma crea los hilos. En la consola los crea
// libkernel, asi que malloc, fopen y printf quedaban sin proteger entre hilos. Esto los activa y hace que
// esperar ceda el procesador en vez de girar en vacio. Autor: MXV9
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#ifdef __PS4__
extern int32_t sceKernelUsleep(unsigned);
extern struct { int can_do_threads, threaded, secure; volatile int threads_minus_1; } __libc;
void PS4_ActivarCandados(void) { __libc.threads_minus_1 = 1; }
#define CEDER() sceKernelUsleep(30)
#else
#include <unistd.h>
#define CEDER() usleep(30)
#endif
static inline void esperar(unsigned *n) { if (++*n < 200) __builtin_ia32_pause(); else if (*n < 240) sched_yield(); else CEDER(); }
// malloc vuelve a intentar despues de cada llamada: alcanza con ceder un rato.
void __wait(volatile int *addr, volatile int *waiters, int val, int priv) { (void)waiters; (void)priv; unsigned n = 0; while (__atomic_load_n(addr, __ATOMIC_ACQUIRE) == val && n < 260) esperar(&n); }
void __lock(volatile int *l) { unsigned n = 0; while (__atomic_exchange_n(l, 1, __ATOMIC_ACQUIRE)) while (__atomic_load_n(l, __ATOMIC_RELAXED)) esperar(&n); }
void __unlock(volatile int *l) { __atomic_store_n(l, 0, __ATOMIC_RELEASE); }
// Candado de FILE: guarda quien lo tiene; devuelve 0 si ya era de este hilo.
#define CAMPO(f) ((volatile int *)((char *)(f) + 0x8C))
static int yo(void) { uint64_t p = (uint64_t)(uintptr_t)pthread_self(); return (int)(((p >> 4) ^ (p >> 34)) & 0x3FFFFFFF) | 1; }
int __lockfile(FILE *f) {
    int me = yo(), z; unsigned n = 0;
    if (__atomic_load_n(CAMPO(f), __ATOMIC_ACQUIRE) == me) return 0;
    while (z = 0, !__atomic_compare_exchange_n(CAMPO(f), &z, me, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED)) esperar(&n);
    return 1;
}
void __unlockfile(FILE *f) { __atomic_store_n(CAMPO(f), 0, __ATOMIC_RELEASE); }
void PS4_CandadoFILE(FILE *f) { *CAMPO(f) = 0; }
