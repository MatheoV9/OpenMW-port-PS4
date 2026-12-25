// Carga el Piglet y el compilador de shaders reales de la consola dentro del simulador. Autor: MXV9
#define _GNU_SOURCE
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <locale.h>
#include <malloc.h>
#include <math.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>
#include <wctype.h>
#include <dlfcn.h>
typedef struct { char n[48]; uintptr_t a; } Exp;
typedef struct { char nom[32]; uint8_t *b; size_t sz; Exp *e; int ne; uintptr_t tls, tlsf, tlsm; } Mod;
Mod mods_r[4]; int nmods_r;
static uintptr_t low = 0x200000000ul; static pthread_mutex_t lowm = PTHREAD_MUTEX_INITIALIZER;
void *bajo(size_t n) { pthread_mutex_lock(&lowm); n = (n + 0x3fff) & ~0x3ffful; void *p = mmap((void *)low, n, 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0); if (p != (void *)low) { fprintf(stderr, "[real] sin memoria baja\n"); _exit(3); } low += n + 0x4000; pthread_mutex_unlock(&lowm); return p; }
void LL(const char *f, ...) { char b[900]; va_list a; va_start(a, f); int n = vsnprintf(b, 900, f, a); va_end(a); if (n > 899) n = 899; syscall(SYS_write, 2, b, n); }
// ---- archivos: los objetos stdout/stderr de la consola son datos
static char s_out[256], s_err[256], s_in[256]; static FILE *F(void *f) { return f == s_out ? stdout : f == s_err ? stderr : f == s_in ? stdin : f; }
static int r_vfprintf(void *f, const char *s, va_list a) { char b[4096]; int n = vsnprintf(b, sizeof b, s, a); if (F(f) == stdout || F(f) == stderr) { LL("%s", b); return n; } return fputs(b, F(f)); }
static int r_fprintf(void *f, const char *s, ...) { va_list a; va_start(a, s); int r = r_vfprintf(f, s, a); va_end(a); return r; }
static int r_printf(const char *s, ...) { va_list a; va_start(a, s); int r = r_vfprintf(s_out, s, a); va_end(a); return r; }
static int r_vprintf(const char *s, va_list a) { return r_vfprintf(s_out, s, a); }
static int r_puts(const char *s) { LL("%s\n", s); return 0; } static int r_putchar(int c) { LL("%c", c); return c; }
extern const char *MP(const char *, char *); static FILE *r_fopen(const char *p, const char *m) { char b[1024]; return fopen(MP(p, b), m); }
static size_t r_fwrite(const void *p, size_t s, size_t n, void *f) { return fwrite(p, s, n, F(f)); } static int r_fflush(void *f) { return fflush(f ? F(f) : 0); } static int r_fputs(const char *s, void *f) { LL("%s", s); return 0; } static int r_fputc(int c, void *f) { LL("%c", c); return c; }
static int r_sprintf_s(char *b, size_t n, const char *f, ...) { va_list a; va_start(a, f); int r = vsnprintf(b, n, f, a); va_end(a); return r; }
static size_t r_strlcat(char *d, const char *s, size_t n) { size_t l = strnlen(d, n), m = strlen(s); if (l + 1 < n) { size_t k = m < n - l - 1 ? m : n - l - 1; memcpy(d + l, s, k); d[l + k] = 0; } return l + m; }
static uint64_t r_guard = 0x1122334455667700ul; static void r_chk(void) { LL("[real] pila pisada\n"); raise(SIGABRT); }
static double r_Sin(double x, unsigned q) { return sin(x + q * M_PI_2); } static float r_FSin(float x, unsigned q) { return sinf(x + q * (float)M_PI_2); } static double r_Log(double x, int d) { return d == 0 ? log(x) : d > 0 ? log10(x) : log2(x); } static float r_FLog(float x, int d) { return d == 0 ? logf(x) : d > 0 ? log10f(x) : log2f(x); }
static unsigned long r_Stoul(const char *s, char **e, int b) { return strtoul(s, e, b); } static double r_Stod(const char *s, char **e, long p) { double v = strtod(s, e); return p ? v * pow(10, p) : v; }
static short r_Dtest(double *p) { return isnan(*p) ? 2 : isinf(*p) ? 1 : *p == 0 ? 0 : fpclassify(*p) == FP_SUBNORMAL ? -2 : -1; } static short r_FDtest(float *p) { return isnan(*p) ? 2 : isinf(*p) ? 1 : *p == 0 ? 0 : -1; }
static short ct[257], lo[257], up[257], cero[1024]; static const short *r_ctype(void) { if (!ct['A' + 1]) for (int c = 0; c < 256; c++) { short f = 0; if (c < 128) { if (isdigit(c)) f |= 0x20; if (isxdigit(c)) f |= 1; if (islower(c)) f |= 0x10; if (isupper(c)) f |= 2; if (ispunct(c)) f |= 8; if (c == ' ') f |= 4; else if (isspace(c)) f |= 0x40; else if (iscntrl(c)) f |= 0x80; if (c == '\t') f |= 0x400; } ct[c + 1] = f; lo[c + 1] = tolower(c); up[c + 1] = toupper(c); } return ct + 1; }
static const short *r_lower(void) { r_ctype(); return lo + 1; } static const short *r_upper(void) { r_ctype(); return up + 1; } static void *r_state(void) { return cero; }
static int r_mbtowcx(wchar_t *w, const char *s, size_t n, void *a, void *b) { if (!s) return 0; if (!n) return -2; if (w) *(uint16_t *)w = (uint8_t)*s; return *s != 0; } static int r_wctombx(char *s, wchar_t w, void *a, void *b) { *s = w; return 1; }
static int g1(uint8_t *g) { if (*g) return 0; return 1; } static void g2(uint8_t *g) { *g = 1; }
extern __thread char guest_tls[]; static pthread_key_t tk; static pthread_once_t to = PTHREAD_ONCE_INIT; static void tkm(void) { pthread_key_create(&tk, free); }
static void *r_tls(uint64_t *ti) { pthread_once(&to, tkm); char *p = pthread_getspecific(tk); Mod *m = &mods_r[ti[0] - 1]; if (!p) { p = calloc(1, m->tlsm + 64); memcpy(p, m->b + m->tls, m->tlsf); pthread_setspecific(tk, p); } return p + ti[1]; }
__asm__(".globl r_setjmp\nr_setjmp: mov %rbx,(%rdi); mov %rbp,8(%rdi); mov %r12,16(%rdi); mov %r13,24(%rdi); mov %r14,32(%rdi); mov %r15,40(%rdi); lea 8(%rsp),%rdx; mov %rdx,48(%rdi); mov (%rsp),%rdx; mov %rdx,56(%rdi); xor %eax,%eax; ret\n"
        ".globl r_longjmp\nr_longjmp: mov %esi,%eax; test %eax,%eax; jnz 1f; inc %eax; 1: mov (%rdi),%rbx; mov 8(%rdi),%rbp; mov 16(%rdi),%r12; mov 24(%rdi),%r13; mov 32(%rdi),%r14; mov 40(%rdi),%r15; mov 48(%rdi),%rsp; jmp *56(%rdi)\n");
extern int r_setjmp(void *); extern void r_longjmp(void *, int);
static void *r_new(size_t n) { return malloc(n ? n : 1); } static int r0(void) { return 0; } static int r1(void) { return 1; } static int r_true(void) { return 1; } static clock_t r_clock(void) { return clock(); }
static uint64_t r_ptime(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000ull + t.tv_nsec / 1000; } static int r_clockg(int id, struct timespec *t) { return clock_gettime(id == 0 ? CLOCK_REALTIME : CLOCK_MONOTONIC, t); }
// ---- memoria de video: archivo en memoria + mapeo bajo, con desmapeo real (como en la consola)
static size_t flex = 236ul << 20; static int r_phys(int a, int f, int m, int t) { return memfd_create("garlic", 0); }
static void *r_mmap(void *a, size_t n, int p, int f, int fd, long off) { n = (n + 0x3fff) & ~0x3ffful; void *r; if (f & 0x10) r = mmap(a, n, 3, MAP_SHARED | MAP_FIXED, fd, off); else { pthread_mutex_lock(&lowm); r = mmap((void *)low, n, 3, (fd >= 0 ? MAP_SHARED : MAP_PRIVATE | MAP_ANONYMOUS) | MAP_FIXED_NOREPLACE, fd, off); low += n + 0x4000; pthread_mutex_unlock(&lowm); } if (getenv("TRAZAM")) LL("[real] mapa %p +%zu KiB\n", r, n >> 10); if (r != MAP_FAILED) flex -= n; return r; }
static int r_munmap(void *a, size_t n) { n = (n + 0x3fff) & ~0x3ffful; if (getenv("TRAZAM")) LL("[real] desmapa %p +%zu KiB\n", a, n >> 10); flex += n; return munmap(a, n); }
static int r_flex(size_t *n) { *n = flex; return 0; }
// ---- monticulo sobre la memoria de sistema del compositor
typedef struct Bl { size_t n; int libre; struct Bl *sig; void *p; } Bl; static Bl *msp; static pthread_mutex_t mspm = PTHREAD_MUTEX_INITIALIZER; static size_t msp_us;
static void *r_mcreate(const char *n, void *b, size_t s, int f) { Bl *x = calloc(1, sizeof *x); x->n = s; x->libre = 1; x->p = b; msp = x; LL("[real] monticulo %s %p %zu MiB\n", n, b, s >> 20); return x; }
static void *r_memalign(void *m, size_t al, size_t n) { if (al < 16) al = 16; n = (n + 15) & ~15ul; pthread_mutex_lock(&mspm); void *r = 0; for (Bl *x = msp; x; x = x->sig) { if (!x->libre) continue; uintptr_t p = ((uintptr_t)x->p + al - 1) & ~(al - 1); size_t pre = p - (uintptr_t)x->p; if (x->n < pre + n) continue; if (pre) { Bl *y = calloc(1, sizeof *y); y->n = x->n - pre; y->libre = 1; y->p = (void *)p; y->sig = x->sig; x->sig = y; x->n = pre; x = y; } if (x->n > n + 64) { Bl *y = calloc(1, sizeof *y); y->n = x->n - n; y->libre = 1; y->p = (char *)x->p + n; y->sig = x->sig; x->sig = y; x->n = n; } x->libre = 0; msp_us += x->n; r = x->p; break; } pthread_mutex_unlock(&mspm); if (!r) LL("[real] monticulo lleno (%zu)\n", n); return r; }
static int r_mfree(void *m, void *p) { if (!p) return 0; pthread_mutex_lock(&mspm); for (Bl *x = msp, *a = 0; x; a = x, x = x->sig) if (x->p == p && !x->libre) { x->libre = 1; msp_us -= x->n; while (x->sig && x->sig->libre) { Bl *y = x->sig; x->n += y->n; x->sig = y->sig; free(y); } if (a && a->libre) { a->n += x->n; a->sig = x->sig; free(x); } break; } pthread_mutex_unlock(&mspm); return 0; }
static int r_mstats(void *m, size_t *s) { s[0] = 128ul << 20; s[1] = s[2] = msp_us; s[3] = 128ul << 20; return 0; }
// ---- compositor falso y procesador minimo de comandos
static void *sysm, *vidm; static size_t sysn = 128ul << 20, vidn = 512ul << 20;
static int r_cinit(size_t sn, size_t vn, int x, int ord) { if (sn) sysn = sn; if (vn) vidn = vn; sysm = bajo(sysn); vidm = bajo(vidn); LL("[real] compositor: %zu MiB sistema, %zu MiB video\n", sysn >> 20, vidn >> 20); return 0; }
static void *r_sysa(void) { return sysm; } static void *r_vida(void) { return vidm; } static size_t r_sysn(void) { return sysn; } static size_t r_vidn(void) { return vidn; }
unsigned long pm_dw, pm_draw, pm_subs; static int pmmal;
static void pm4(const uint32_t *p, size_t n, int nivel) {
    if (nivel > 3) return; const uint32_t *e = p + n; pm_dw += n;
    while (p < e) { uint32_t h = *p; int t = h >> 30; if (t == 2) { p++; continue; } unsigned c = (h >> 16 & 0x3fff) + 1; if (t == 0) { p += 1 + c; continue; } if (t != 3) { if (!pmmal++) LL("[pm4] paquete raro %08x\n", h); return; }
        const uint32_t *q = p + 1; int op = h >> 8 & 0xff; uint64_t a;
        switch (op) {
        case 0x47: case 0x49: a = q[1] | (uint64_t)(q[2] & 0xffff) << 32; { unsigned ds = q[2] >> 29; if (op == 0x49) break; if (ds == 1) *(uint32_t *)a = q[3]; else if (ds == 2) *(uint64_t *)a = q[3] | (uint64_t)q[4] << 32; else if (ds >= 3) *(uint64_t *)a = r_ptime() * 100; } break;
        case 0x48: a = q[1] | (uint64_t)(q[2] & 0xffff) << 32; if ((q[2] >> 29) == 2) *(uint32_t *)a = q[3]; break;
        case 0x37: a = q[1] | (uint64_t)(q[2] & 0xffff) << 32; if ((q[0] >> 8 & 15) == 5 || (q[0] >> 8 & 15) == 2 || (q[0] >> 8 & 15) == 1 || (q[0] >> 8 & 15) == 4) memcpy((void *)a, q + 3, (c - 3) * 4); break;
        case 0x3F: case 0x33: a = q[0] | (uint64_t)(q[1] & 0xffff) << 32; if (a) pm4((void *)a, q[2] & 0xfffff, nivel + 1); break;
        case 0x27: case 0x2D: case 0x2B: case 0x35: case 0x36: case 0x30: pm_draw++; break;
        }
        p += 1 + c; } }
static struct { const uint32_t *d; unsigned n; } cola[512]; static int nc;
static int r_ctx(const uint32_t *d, unsigned n, const uint32_t *c, unsigned m) { if (nc < 512) { cola[nc].d = d; cola[nc++].n = n; } return 0; }
static int r_flush(void) { for (int i = 0; i < nc; i++) pm4(cola[i].d, cola[i].n / 4, 0); pm_subs += nc; nc = 0; return 0; }
static int r_byname(const char *n) { LL("[real] pide %s\n", n); return 0; } static int r_reg(int k, int *v) { *v = 0; return 0; }
static void falta_r(const char *n) { LL("[real] FALTA %s\n", n); raise(SIGSEGV); }
void *stub_r(const char *n) { static uint8_t *p; if (!p) p = mmap(0, 65536, 7, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); uint8_t *s = p; *p++ = 0x48; *p++ = 0xBF; memcpy(p, &n, 8); p += 8; *p++ = 0x48; *p++ = 0xB8; void *f = falta_r; memcpy(p, &f, 8); p += 8; *p++ = 0xFF; *p++ = 0xD0; return s; }
static uint8_t vt[512]; static void *r_locale(void) { return cero; }
extern int *g_error(void); extern void *hallar_k(const char *);
static const struct { const char *n; void *f; } H[] = {
#define X(a, b) { #a, (void *)b },
#define Y(a) { #a, (void *)a },
X(_Stdout, s_out) X(_Stderr, s_err) X(_Stdin, s_in) X(vfprintf, r_vfprintf) X(fprintf, r_fprintf) X(printf, r_printf) X(vprintf, r_vprintf) X(puts, r_puts) X(putchar, r_putchar) X(fwrite, r_fwrite) X(fopen, r_fopen) X(fflush, r_fflush) X(fputs, r_fputs) X(fputc, r_fputc) X(sprintf_s, r_sprintf_s) X(strlcat, r_strlcat) X(__stack_chk_guard, &r_guard) X(__stack_chk_fail, r_chk)
X(_Sin, r_Sin) X(_FSin, r_FSin) X(_Log, r_Log) X(_FLog, r_FLog) X(_Stoul, r_Stoul) X(_Stod, r_Stod) X(_Dtest, r_Dtest) X(_FDtest, r_FDtest) X(_Getpctype, r_ctype) X(_Getptolower, r_lower) X(_Getptoupper, r_upper) X(_Getpwcstate, r_state) X(_Getpmbstate, r_state) X(_Mbtowcx, r_mbtowcx) X(_Wctombx, r_wctombx) X(_Locksyslock, r0) X(_Unlocksyslock, r0)
X(__cxa_guard_acquire, g1) X(__cxa_guard_release, g2) X(__cxa_atexit, r0) X(__cxa_finalize, r0) X(__cxa_pure_virtual, r_chk) X(__tls_get_addr, r_tls) X(setjmp, r_setjmp) X(longjmp, r_longjmp) X(_Znwm, r_new) X(_Znam, r_new) X(_ZdlPv, free) X(_ZdaPv, free) X(clock_1700, r_clock) X(fopen_s, r1)
X(_ZNSt8ios_base4InitC1Ev, r0) X(_ZNSt8ios_base4InitD1Ev, r0) X(_ZNSt6_WinitC1Ev, r0) X(_ZNSt6_WinitD1Ev, r0) X(_ZNSt8_LocinfoC1EPKc, r0) X(_ZNSt8_LocinfoD1Ev, r0) X(_ZSt21_sceLibcClassicLocale, vt) X(_ZSt4_Fpz, vt) X(_ZSt7_BADOFF, vt) X(_ZTVNSt8ios_base7failureE, vt) X(_ZTVSt12system_error, vt) X(_ZTVSt13runtime_error, vt) X(Need_sceLibcInternal, vt)
X(clock_gettime, r_clockg) X(physhm_open, r_phys) X(mmap, r_mmap) X(munmap, r_munmap) X(sceKernelAvailableFlexibleMemorySize, r_flex) X(sceLibcMspaceCreate, r_mcreate) X(sceLibcMspaceDestroy, r0) X(sceLibcMspaceMemalign, r_memalign) X(sceLibcMspaceFree, r_mfree) X(sceLibcMspaceMallocStats, r_mstats)
X(sceCompositorInitWithProcessOrder, r_cinit) X(sceCompositorGetSystemAddress, r_sysa) X(sceCompositorGetVideoAddress, r_vida) X(sceCompositorGetSystemSize, r_sysn) X(sceCompositorGetVideoSize, r_vidn) X(sceCompositorSetGnmContextCommand, r_ctx) X(sceCompositorFlush, r_flush)
X(sceCompositorAllocateIndex, r1) X(sceCompositorGetCanvasHandle, r1) X(sceSysmoduleLoadModuleByNameInternal, r_byname) X(sceRegMgrNonSysGetInt, r_reg) X(pthread_mutex_setname_np, r0) X(sceDeci4hCreateHostProcessAndWait, r1) X(sceSysmoduleLoadModule, r1) X(__error, g_error)
X(sceApplicationInitialize, r0) X(sceApplicationSetCanvasHandle, r0) X(sceCompositorCheckCrash, r0) X(sceCompositorInsertThreadTraceMarker, r0) X(sceCompositorIsDebugCaptureEnabled, r0) X(sceCompositorLockCommandBuffer, r0) X(sceCompositorReleaseCommandBuffer, r0) X(sceCompositorReleaseIndex, r0) X(sceCompositorSetCompositeCanvasCommandInC, r0) X(sceCompositorSetDebugPositionCommand, r0) X(sceCompositorSetFlipCommand, r0) X(sceCompositorSetInvisibleCanvasCommand, r0) X(sceCompositorSetPatchCommand, r0) X(sceCompositorSetPostEventCommand, r0) X(sceCompositorWaitPostEvent, r0) X(sceKernelIsNeoMode, r0) X(sceSysmoduleLoadModuleInternal, r0) X(sceSysmoduleUnloadModuleInternal, r0) X(sceKernelGetProcessTime, r_ptime)
X(_Atomic_fetch_add_4, 0) X(_Atomic_fetch_sub_4, 0)
};
static unsigned fa(volatile unsigned *p, unsigned v) { return __sync_fetch_and_add(p, v); } static unsigned fs(volatile unsigned *p, unsigned v) { return __sync_fetch_and_sub(p, v); }
static void *host(const char *n) {
    if (!strcmp(n, "_Atomic_fetch_add_4")) return fa; if (!strcmp(n, "_Atomic_fetch_sub_4")) return fs;
    for (size_t i = 0; i < sizeof H / sizeof *H; i++) if (!strcmp(H[i].n, n)) return H[i].f;
    if (!strncmp(n, "pthread_", 8) || !strcmp(n, "stat") || !strcmp(n, "fstat")) { void *k = hallar_k(n); if (k) return k; }
    static const char *ok[] = { "exp2", "exp2f", "exp", "pow", "powf", "fmod", "ldexp", "modf", "modff", "fclose", "fopen", "fread", "fseek", "ftell", "ferror", "fileno", "getc", "free", "malloc", "calloc", "realloc", "malloc_usable_size", "memcpy", "memset", "memmove", "memcmp", "memchr", "strcmp", "strlen", "strncmp", "strncpy", "strstr", "strcasecmp", "strncasecmp", "strchr", "strrchr", "strcpy", "strcspn", "strdup", "strftime", "strncat", "strnlen", "strtol", "sscanf", "snprintf", "sprintf", "vsnprintf", "qsort", "usleep", "localtime", "gmtime", "mktime", "time", "localeconv", "abort", "exit", "getpid", "ftruncate", "close", "read", 0 };
    for (int i = 0; ok[i]; i++) if (!strcmp(ok[i], n)) return dlsym(RTLD_DEFAULT, n); return 0; }
void *real_exp(const char *n) { for (int m = 0; m < nmods_r; m++) for (int i = 0; i < mods_r[m].ne; i++) if (!strcmp(mods_r[m].e[i].n, n)) return (void *)mods_r[m].e[i].a; return 0; }
static void cargar(const char *nom, uintptr_t en) {
    char p[256]; snprintf(p, 256, "/home/claude/anal/%s.img", nom); int fd = open(p, O_RDONLY); struct stat s; fstat(fd, &s); Mod *m = &mods_r[nmods_r]; strcpy(m->nom, nom); m->sz = s.st_size; m->b = mmap((void *)en, s.st_size, 7, MAP_PRIVATE | MAP_FIXED, fd, 0); close(fd);
    snprintf(p, 256, "/home/claude/anal/%s.txt", nom); FILE *f = fopen(p, "r"); char l[600]; m->e = calloc(1024, sizeof(Exp)); nmods_r++;
    for (int pas = 0; pas < 2; pas++) { rewind(f); while (fgets(l, 600, f)) { unsigned long a, b, c; int t; char n[500]; if (pas == 0 && sscanf(l, "E %lx %47s", &a, n) == 2) { strncpy(m->e[m->ne].n, n, 47); m->e[m->ne++].a = en + a; } else if (pas == 0 && sscanf(l, "T %lx %lx %lx", &a, &b, &c) == 3) m->tls = a, m->tlsf = b, m->tlsm = c;
        else if (pas == 1 && sscanf(l, "R %d %lx %lx %lx %499s", &t, &a, &b, &c, n) == 5) { uint64_t *w = (void *)(m->b + a), v = 0; if (t == 8) { *w = en + b; continue; } if (t == 16) { *w = nmods_r; continue; } if (t == 17) { *w = b; continue; }
            if (c) v = en + c; else { v = (uint64_t)real_exp(n); if (!v) v = (uint64_t)host(n); if (!v) { if (t != 7) LL("[real] %s: sin %s (tipo %d)\n", nom, n, t); v = (uint64_t)stub_r(strdup(n)); } } *w = v + (t == 1 ? b : 0); } } }
    fclose(f); ((int (*)(size_t, void *, void *))m->b)(0, 0, 0); LL("[real] %s en %p, %d funciones\n", nom, m->b, m->ne); }
void reales_cargar(void) { cargar("libSceShaccVSH", 0x81000000); cargar("libScePigletv2VSH", 0x80000000); }
