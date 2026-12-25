/* Memoria de video para Piglet. Autor: MXV9
   Piglet saca texturas y mallas de la memoria flexible del programa: 236 MB como mucho, y cuando se llena se cae.
   Pide de a bloques con physhm_open + ftruncate + mmap. Aca esas llamadas se responden con memoria directa del mismo
   tipo (GARLIC, CPU y GPU), de la que la consola tiene mucha libre. Si algo no coincide, todo queda como venia. */
#include "../../SDL_internal.h"
#ifdef __PS4__
#include <orbis/libkernel.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include "SDL_atomic.h"

unsigned long PS4_VideoBytes; /* lo que tiene pedido Piglet, para el medidor */
#define FALSO 0x5A5A5A
enum { NB = 512 };
static struct { uintptr_t p; size_t n; int64_t en; } s_b[NB];
static SDL_SpinLock s_can;
static int (*o_physhm)(int, int, int, int);
static int (*o_ftruncate)(int, int64_t);
static void *(*o_mmap)(void *, size_t, int, int, int, int64_t);
static int (*o_munmap)(void *, size_t);
static int (*o_close)(int);
static int (*o_flexible)(size_t *);

static int m_physhm(int a, int f, int m, int t) { return a == 1 ? FALSO : o_physhm(a, f, m, t); }
static int m_ftruncate(int fd, int64_t n) { return fd == FALSO ? 0 : o_ftruncate(fd, n); }
static int m_close(int fd) { return fd == FALSO ? 0 : o_close(fd); }
static int m_flexible(size_t *n) { const int r = o_flexible(n); if (r == 0 && *n < (64u << 20)) *n = 64u << 20; return r; }
static void *m_mmap(void *a, size_t n, int prot, int fl, int fd, int64_t off)
{
    const size_t g = (n + 0xFFFF) & ~(size_t)0xFFFF;
    off_t en = 0;
    void *p = NULL;
    int i, r;
    if (fd != FALSO) {
        return o_mmap(a, n, prot, fl, fd, off);
    }
    SDL_AtomicLock(&s_can);
    for (i = 0; i < NB && s_b[i].p; i++) { }
    if (i < NB) {
        r = sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), g, 0x10000, 3, &en);
        if (r == 0) {
            r = sceKernelMapDirectMemory(&p, g, 0x33, 0, en, 0x10000);
            if (r == 0 && p) {
                s_b[i].p = (uintptr_t)p;
                s_b[i].n = g;
                s_b[i].en = en;
                PS4_VideoBytes += g;
                SDL_AtomicUnlock(&s_can);
                return p;
            }
            sceKernelReleaseDirectMemory(en, g);
        }
        printf("[PS4] memoria de video: no hay %u MB mas (0x%08X), en uso %lu MB\n", (unsigned)(g >> 20), (unsigned)r, PS4_VideoBytes >> 20);
    }
    SDL_AtomicUnlock(&s_can);
    r = o_physhm(1, 0xa02, 0x180, 3); /* como lo hacia Piglet */
    if (r < 0) {
        return MAP_FAILED;
    }
    p = o_ftruncate(r, (int64_t)n) == 0 ? o_mmap(a, n, prot, fl, r, off) : MAP_FAILED;
    o_close(r);
    return p;
}
static int m_munmap(void *p, size_t n)
{
    int i;
    SDL_AtomicLock(&s_can);
    for (i = 0; i < NB && s_b[i].p != (uintptr_t)p; i++) { }
    if (i < NB && p) {
        const int64_t en = s_b[i].en;
        const size_t g = s_b[i].n;
        s_b[i].p = 0;
        PS4_VideoBytes -= g;
        SDL_AtomicUnlock(&s_can);
        sceKernelMunmap(p, g);
        return sceKernelReleaseDirectMemory(en, g) == 0 ? 0 : -1;
    }
    SDL_AtomicUnlock(&s_can);
    return o_munmap(p, n);
}

static int se_puede(void *p, uint32_t bits)
{
    void *a = NULL, *b = NULL;
    int32_t prot = 0;
    return sceKernelQueryMemoryProtection(p, &a, &b, &prot) == 0 && ((uint32_t)prot & bits) == bits;
}
/* Devuelve 1 si Piglet va a usar memoria directa. */
int PS4_AmpliarVideo(int modulo)
{
    /* funcion de Piglet que pide un bloque, para no tocar nada si el modulo es otro */
    static const unsigned char firma[] = { 0x55, 0x48, 0x89, 0xE5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x53, 0x49, 0x89, 0xFE, 0x49, 0x89, 0xF7,
        0xBF, 0x01, 0x00, 0x00, 0x00, 0xBE, 0x02, 0x0A, 0x00, 0x00, 0xBA, 0x80, 0x01, 0x00, 0x00, 0xB9, 0x03, 0x00, 0x00, 0x00 };
    static const struct { unsigned stub; void *mio; void **orig; } T[] = { { 0x1A8, (void *)m_close, (void **)&o_close }, { 0x1C8, (void *)m_ftruncate, (void **)&o_ftruncate },
        { 0x208, (void *)m_mmap, (void **)&o_mmap }, { 0x218, (void *)m_munmap, (void **)&o_munmap }, { 0x228, (void *)m_physhm, (void **)&o_physhm },
        { 0x248, (void *)m_flexible, (void **)&o_flexible } };
    void **got[SDL_arraysize(T)];
    OrbisKernelModuleInfo mi;
    unsigned char *base;
    unsigned i;
    int r;
    memset(&mi, 0, sizeof mi);
    mi.size = sizeof mi;
    r = sceKernelGetModuleInfo(modulo, &mi);
    base = (unsigned char *)mi.segmentInfo[0].address;
    if (r != 0 || !base || mi.segmentInfo[0].size < 0xA0000 || !se_puede(base + 0x27D20, 1) || memcmp(base + 0x27D20, firma, sizeof firma) != 0) {
        printf("[PS4] memoria de video: modulo no reconocido (0x%08X, %p)\n", (unsigned)r, (void *)base);
        return 0;
    }
    for (i = 0; i < SDL_arraysize(T); i++) {
        const unsigned char *s = base + T[i].stub;
        int32_t d;
        if (s[0] != 0xFF || s[1] != 0x25) {
            printf("[PS4] memoria de video: enlace %u distinto\n", i);
            return 0;
        }
        memcpy(&d, s + 2, 4);
        got[i] = (void **)(s + 6 + d);
    }
    for (i = 0; i < SDL_arraysize(T); i++) {
        void *pag = (void *)((uintptr_t)got[i] & ~(uintptr_t)0x3FFF);
        if (!se_puede(got[i], 3)) {
            r = sceKernelMprotect(pag, 0x4000, 3);
        }
        if (!se_puede(got[i], 3) || !*got[i]) {
            printf("[PS4] memoria de video: no deja escribir (0x%08X)\n", (unsigned)r);
            return 0;
        }
    }
    for (i = 0; i < SDL_arraysize(T); i++) {
        *T[i].orig = *got[i];
    }
    for (i = 0; i < SDL_arraysize(T); i++) {
        *got[i] = T[i].mio;
    }
    return 1;
}
#endif
