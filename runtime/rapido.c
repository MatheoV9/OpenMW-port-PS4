// PS4: la libc del SDK copia, compara y reserva memoria con codigo generico y un solo candado para todos los hilos.
// Aca van versiones con SSE y una reserva chica por hilo que evita ese candado casi siempre. Autor: MXV9
#include <emmintrin.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#define L(p) _mm_loadu_si128((const __m128i *)(p))
#define G(p, v) _mm_storeu_si128((__m128i *)(p), v)
typedef uint64_t __attribute__((may_alias, aligned(1))) u8b; typedef uint32_t __attribute__((may_alias, aligned(1))) u4b; typedef uint16_t __attribute__((may_alias, aligned(1))) u2b;
static inline __attribute__((always_inline)) void chico(uint8_t *d, const uint8_t *s, size_t n) { // hasta 16
    if (n >= 8) { uint64_t a = *(const u8b *)s, b = *(const u8b *)(s + n - 8); *(u8b *)d = a; *(u8b *)(d + n - 8) = b; }
    else if (n >= 4) { uint32_t a = *(const u4b *)s, b = *(const u4b *)(s + n - 4); *(u4b *)d = a; *(u4b *)(d + n - 4) = b; }
    else if (n) { uint8_t a = s[0], b = s[n - 1]; if (n == 3) { uint8_t c = s[1]; d[1] = c; } d[0] = a; d[n - 1] = b; } }
void *memmove(void *dd, const void *ss, size_t n) {
    uint8_t *d = dd; const uint8_t *s = ss;
    if (n <= 16) { chico(d, s, n); return dd; }
    if (n <= 32) { __m128i a = L(s), b = L(s + n - 16); G(d, a); G(d + n - 16, b); return dd; }
    if (n <= 64) { __m128i a = L(s), b = L(s + 16), c = L(s + n - 32), e = L(s + n - 16); G(d, a); G(d + 16, b); G(d + n - 32, c); G(d + n - 16, e); return dd; }
    if ((size_t)(d - s) >= n) { // hacia adelante
        const __m128i f0 = L(s + n - 64), f1 = L(s + n - 48), f2 = L(s + n - 32), f3 = L(s + n - 16); uint8_t *fin = d + n; const __m128i p = L(s); size_t k = 16 - ((uintptr_t)d & 15); uint8_t *q = d + k; s += k; 
        if ((size_t)(q - s) >= 64 || q < s) { __m128i pr = p; int primero = 1; for (; q + 64 < fin; q += 64, s += 64) { const __m128i a = L(s), b = L(s + 16), c = L(s + 32), e = L(s + 48); if (primero) { G(d, pr); primero = 0; } _mm_store_si128((__m128i *)q, a); _mm_store_si128((__m128i *)(q + 16), b); _mm_store_si128((__m128i *)(q + 32), c); _mm_store_si128((__m128i *)(q + 48), e); } if (primero) G(d, pr); G(fin - 64, f0); G(fin - 48, f1); G(fin - 32, f2); G(fin - 16, f3); return dd; }
        s -= k; }
    { const __m128i i0 = L(s), i1 = L(s + 16), i2 = L(s + 32), i3 = L(s + 48); size_t k = n; for (; k > 64; k -= 64) { const __m128i a = L(s + k - 16), b = L(s + k - 32), c = L(s + k - 48), e = L(s + k - 64); G(d + k - 16, a); G(d + k - 32, b); G(d + k - 48, c); G(d + k - 64, e); } G(d, i0); G(d + 16, i1); G(d + 32, i2); G(d + 48, i3); }
    return dd;
}
void *memcpy(void *restrict dd, const void *restrict ss, size_t n) {
    uint8_t *d = dd; const uint8_t *s = ss;
    if (n <= 16) { chico(d, s, n); return dd; }
    if (n <= 32) { __m128i a = L(s), b = L(s + n - 16); G(d, a); G(d + n - 16, b); return dd; }
    if (n <= 64) { __m128i a = L(s), b = L(s + 16), c = L(s + n - 32), e = L(s + n - 16); G(d, a); G(d + 16, b); G(d + n - 32, c); G(d + n - 16, e); return dd; }
    return memmove(dd, ss, n);
}
void *memset(void *dd, int c, size_t n) {
    uint8_t *d = dd; const uint64_t v = 0x0101010101010101ull * (uint8_t)c;
    if (n <= 16) { if (n >= 8) { *(u8b *)d = v; *(u8b *)(d + n - 8) = v; } else if (n >= 4) { *(u4b *)d = (uint32_t)v; *(u4b *)(d + n - 4) = (uint32_t)v; } else if (n) { d[0] = (uint8_t)c; d[n - 1] = (uint8_t)c; d[n / 2] = (uint8_t)c; } return dd; }
    const __m128i x = _mm_set1_epi8((char)c); G(d, x); G(d + n - 16, x); if (n <= 32) return dd;
    uint8_t *q = (uint8_t *)(((uintptr_t)d + 16) & ~15ull), *fin = d + n - 16; for (; q + 48 < fin; q += 64) { _mm_store_si128((__m128i *)q, x); _mm_store_si128((__m128i *)(q + 16), x); _mm_store_si128((__m128i *)(q + 32), x); _mm_store_si128((__m128i *)(q + 48), x); } for (; q < fin; q += 16) _mm_store_si128((__m128i *)q, x);
    return dd;
}
int memcmp(const void *aa, const void *bb, size_t n) {
    const uint8_t *a = aa, *b = bb;
    while (n >= 16) { const unsigned m = (unsigned)_mm_movemask_epi8(_mm_cmpeq_epi8(L(a), L(b))) ^ 0xFFFFu; if (m) { const int i = __builtin_ctz(m); return a[i] - b[i]; } a += 16; b += 16; n -= 16; }
    if (n >= 8) { const uint64_t x = *(const u8b *)a, y = *(const u8b *)b; if (x != y) { const int i = __builtin_ctzll(x ^ y) / 8; return a[i] - b[i]; } a += 8; b += 8; n -= 8; }
    for (; n; n--, a++, b++) if (*a != *b) return *a - *b;
    return 0;
}
int bcmp(const void *a, const void *b, size_t n) { return memcmp(a, b, n); }
size_t strlen(const char *s) { const char *p = (const char *)((uintptr_t)s & ~15ull); unsigned m = (unsigned)_mm_movemask_epi8(_mm_cmpeq_epi8(_mm_load_si128((const __m128i *)p), _mm_setzero_si128())) >> ((uintptr_t)s & 15); if (m) return (size_t)__builtin_ctz(m); for (;;) { p += 16; m = (unsigned)_mm_movemask_epi8(_mm_cmpeq_epi8(_mm_load_si128((const __m128i *)p), _mm_setzero_si128())); if (m) return (size_t)(p - s) + (size_t)__builtin_ctz(m); } }
// ---- reserva por hilo delante del malloc de musl. Un bloque lleva su tamano en p[-8]: multiplo de 32, bit 0 = en uso.
extern void *__real_malloc(size_t); extern void __real_free(void *); extern void *__real_calloc(size_t, size_t);
#ifdef DEPURA
#include "depura.inc"
#else
enum { CL = 66 }; // hasta 2 KiB
static __thread struct { void *l[CL]; uint32_t n[CL]; } T __attribute__((tls_model("local-exec")));
// Los bloques que sobran en un hilo pasan de a tandas a una reserva comun, asi el hilo que arma el cuadro reusa lo que
// libera el que dibuja sin pasar por el malloc general.
enum { TANDA = 64, PILA = 256 };
static struct { volatile int candado; int n; void *t[PILA]; } C[CL] __attribute__((aligned(64)));
static inline unsigned tope(size_t c) { const unsigned n = (256u << 10) / (unsigned)(32 * c); return n > 4096 ? 4096 : n < 2 * TANDA ? 2 * TANDA : n; }
// Lo que guarda la reserva comun de cada tamano: 1 MiB como mucho (antes podian quedar cientos de MB sin usar).
static inline int lugares(size_t c) { const int n = (1 << 20) / (int)(TANDA * 32 * c); return n > PILA ? PILA : n < 4 ? 4 : n; }
static inline void cerrar(size_t c) { while (__atomic_exchange_n(&C[c].candado, 1, __ATOMIC_ACQUIRE)) while (C[c].candado) __builtin_ia32_pause(); }
static inline void abrir(size_t c) { __atomic_store_n(&C[c].candado, 0, __ATOMIC_RELEASE); }
static __attribute__((noinline)) void *reponer(size_t c, size_t n) { void *p = 0; if (C[c].n) { cerrar(c); if (C[c].n) p = C[c].t[--C[c].n]; abrir(c); } if (!p) return __real_malloc(n); T.l[c] = *(void **)p; T.n[c] = TANDA - 1; return p; }
static __attribute__((noinline)) void sobrante(size_t c) { void *a = T.l[c], *q = a; for (int i = 1; i < TANDA; i++) q = *(void **)q; T.l[c] = *(void **)q; *(void **)q = 0; T.n[c] -= TANDA; cerrar(c); if (C[c].n < lugares(c)) { C[c].t[C[c].n++] = a; a = 0; } abrir(c); while (a) { q = *(void **)a; __real_free(a); a = q; } }
void *__wrap_malloc(size_t n) { const size_t c = (n + 47) >> 5; if (__builtin_expect(c < CL, 1)) { void *p = T.l[c]; if (__builtin_expect(p != 0, 1)) { T.l[c] = *(void **)p; T.n[c]--; return p; } return reponer(c, n); } return __real_malloc(n); }
void __wrap_free(void *p) { if (!p) return; const size_t t = ((const size_t *)p)[-1], c = t >> 5;
    if (__builtin_expect((t & 1) && c < CL, 1)) { *(void **)p = T.l[c]; T.l[c] = p; if (__builtin_expect(++T.n[c] > tope(c), 0)) sobrante(c); return; } __real_free(p); }
void *__wrap_calloc(size_t a, size_t b) { size_t n; if (__builtin_mul_overflow(a, b, &n)) return 0; if (((n + 47) >> 5) < CL) { void *p = __wrap_malloc(n); if (p) memset(p, 0, n); return p; } return __real_calloc(a, b); }
#endif
// El realloc de musl cuenta con mremap, que la consola no tiene: al achicar un bloque grande copiaba el tamano viejo entero
// sobre el nuevo y pisaba la memoria vecina. Los bloques grandes (bit 0 en cero: mapeados aparte) se mueven aca.
extern void *__real_realloc(void *, size_t);
void *__wrap_realloc(void *p, size_t n) {
    if (!p) return __wrap_malloc(n);
    const size_t t = ((const size_t *)p)[-1];
    if (t & 1) return __real_realloc(p, n);
    const size_t viejo = t - 16; if (n <= viejo && n >= viejo / 2) return p;
    void *q = __wrap_malloc(n); if (!q) return n <= viejo ? p : 0;
    memcpy(q, p, n < viejo ? n : viejo); __wrap_free(p); return q; }
