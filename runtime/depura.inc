// solo para pruebas (-DDEPURA): retiene lo liberado y avisa si alguien lo toca despues
__thread struct { void *l[66]; uint32_t n[66]; } T_dep __attribute__((used, tls_model("local-exec")));
extern int printf(const char *, ...); extern int _start(void);
typedef struct { void *p; uint32_t a[12]; } Reg; enum { NH = 1 << 21, NQ = 1 << 17 };
static Reg *H; static struct { void *p; size_t n; uint32_t f[12]; } *Q; static unsigned qi; static volatile int cq; static int dentro;
static void traza(uint32_t *o) { uintptr_t *fp = __builtin_frame_address(0); int k = 0; for (int i = 0; i < 13 && fp && !((uintptr_t)fp & 7); i++) { uintptr_t r = fp[1] - (uintptr_t)&_start; if (r > 0x6000000) break; if (i) o[k++] = (uint32_t)r; uintptr_t *s = (uintptr_t *)fp[0]; if (s <= fp || (uintptr_t)s - (uintptr_t)fp > 1 << 20) break; fp = s; } while (k < 12) o[k++] = 0; }
static void muestra(const char *t, const uint32_t *o) { printf("  %s", t); for (int i = 0; i < 12 && o[i]; i++) printf(" 0x%x", o[i]); printf("\n"); }
static Reg *lugar(void *p, int crear) { unsigned h = (unsigned)(((uintptr_t)p >> 5) * 2654435761u) & (NH - 1); for (int i = 0; i < 64; i++, h = (h + 1) & (NH - 1)) if (H[h].p == p || (crear && !H[h].p)) return &H[h]; return crear ? &H[h] : 0; }
static void cq_(void) { while (__atomic_exchange_n(&cq, 1, __ATOMIC_ACQUIRE)) while (cq) __builtin_ia32_pause(); }
static void cqa(void) { __atomic_store_n(&cq, 0, __ATOMIC_RELEASE); }
void *__wrap_malloc(size_t n) { if (!H) T_dep.n[0]++; if (!H) { cq_(); if (!H) { Q = __real_malloc(NQ * sizeof *Q); memset(Q, 0, NQ * sizeof *Q); Reg *h = __real_malloc(NH * sizeof *H); memset(h, 0, NH * sizeof *H); H = h; } cqa(); }
    void *p = __real_malloc(n); if (p && n < 2048) { cq_(); Reg *r = lugar(p, 1); r->p = p; traza(r->a); cqa(); } return p; }
static int malos; static void revisa(void *p, size_t n, const uint32_t *f) { const uint8_t *b = p; for (size_t i = 0; i < n; i++) if (b[i] != 0xDD) { if (malos++ < 12) { printf("[DEPURA] tocado despues de liberar: %p largo %zu en +%zu:", p, n, i); for (size_t k = i & ~7ull; k < n && k < (i & ~7ull) + 64; k += 8) printf(" %llx", *(unsigned long long *)(b + k)); printf("\n"); Reg *r = lugar(p, 0); if (r) muestra("pedido", r->a); muestra("liberado", f); } return; } }
void __wrap_free(void *p) { if (!p) return; const size_t t = ((const size_t *)p)[-1]; if (!(t & 1) || t > 2100 || !Q) { __real_free(p); return; } const size_t n = (t & ~31ull) - 16;
    cq_(); const uint64_t *w = p; if (n >= 16 && w[0] == 0xDDDDDDDDDDDDDDDDull && w[1] == w[0]) for (unsigned i = 1; i < NQ; i++) { unsigned j = (qi - i) & (NQ - 1); if (Q[j].p == p) { if (malos++ < 12) { uint32_t o[12]; traza(o); printf("[DEPURA] liberado dos veces %p largo %zu\n", p, n); muestra("ahora", o); muestra("antes", Q[j].f); } cqa(); return; } }
    memset(p, 0xDD, n); void *v = Q[qi].p; size_t vn = Q[qi].n; if (v) revisa(v, vn, Q[qi].f); Q[qi].p = p; Q[qi].n = n; traza(Q[qi].f); qi = (qi + 1) & (NQ - 1); cqa(); if (v) __real_free(v); }
void depura_todo(void) { cq_(); for (unsigned i = 0; i < NQ; i++) if (Q[i].p) revisa(Q[i].p, Q[i].n, Q[i].f); printf("[DEPURA] revisado, %d malos\n", malos); cqa(); }
void *__wrap_calloc(size_t a, size_t b) { size_t n; if (__builtin_mul_overflow(a, b, &n)) return 0; void *p = __wrap_malloc(n); if (p) memset(p, 0, n); return p; }
void depura_quien(void *p) { printf("[DEPURA] quien libero %p\n", p); for (unsigned i = 1; i < NQ; i++) { unsigned j = (qi - i) & (NQ - 1); if (Q[j].p == p) { printf("  hace %u\n", i); muestra("liberado", Q[j].f); Reg *r = lugar(p, 0); if (r) muestra("pedido", r->a); return; } } printf("  no esta\n"); }
