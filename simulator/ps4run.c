// Ejecuta en Linux el ELF de un programa de PS4 (OpenOrbis) imitando libkernel y los modulos que usa.
// Solo para encontrar fallas del programa propio. Autor: MXV9
#define _GNU_SOURCE
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <dirent.h>
#include <dlfcn.h>
#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <sys/uio.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>
#ifndef TLSN
#define TLSN 0x258
#endif
__thread char guest_tls[TLSN] __attribute__((aligned(8)));   // queda justo debajo de %fs, donde la espera el programa
/* idioma de la consola: 1 ingles, 3 español, 20 español de Latinoamerica */
static __attribute__((sysv_abi)) long g_param(int id, int *v) { *v = id == 1 ? atoi(getenv("LENGUA") ? getenv("LENGUA") : "20") : 0; return 0; }
static __attribute__((sysv_abi)) long g_vib(int h, unsigned char *v) { fprintf(stderr, "[emu] vibra %d %d\n", v[0], v[1]); return 0; }
static __attribute__((sysv_abi)) long g_luz(int h, unsigned char *c) { fprintf(stderr, "[emu] luz %d %d %d\n", c[0], c[1], c[2]); return 0; }
static uint8_t *base; uint8_t *base_inv; static size_t total; static const uint8_t *tdata; static size_t tdata_n, tls_mem;
static int traza;
static void L(const char *f, ...) { char b[600]; va_list a; va_start(a, f); int n = vsnprintf(b, 600, f, a); va_end(a); if (n > 599) n = 599; syscall(SYS_write, 2, b, n); }
static void tls_init(void) { memset(guest_tls, 0, TLSN); char *fs; __asm__("mov %%fs:0,%0" : "=r"(fs)); if (guest_tls + TLSN != fs) { L("[emu] TLS corrido %ld\n", (long)(fs - guest_tls - TLSN)); _exit(9); } memcpy(fs - ((tls_mem + 7) & ~7ul), tdata, tdata_n); }

// ---- errno de FreeBSD
static pthread_key_t kerr; static pthread_once_t konce = PTHREAD_ONCE_INIT; static void kmk(void) { pthread_key_create(&kerr, free); }
int *g_error(void) { pthread_once(&konce, kmk); int *p = pthread_getspecific(kerr); if (!p) { p = calloc(1, 64); pthread_setspecific(kerr, p); } return p; }
static int E2(int e) { switch (e) { case EAGAIN: return 35; case ETIMEDOUT: return 60; case ENOTEMPTY: return 66; case ENAMETOOLONG: return 63; case ELOOP: return 62; case EDEADLK: return 11; case ENOSYS: return 78; case EOPNOTSUPP: return 45; } return e; }
static long R(long r) { if (r == -1) *g_error() = E2(errno); return r; }
// ---- rutas
const char *MP(const char *p, char *b) {
    const char *r = getenv("PS4ROOT"); 
    if (p[0] != '/') { L("[emu] RUTA RELATIVA '%s'\n", p); snprintf(b, 1024, "/no_existe/%s", p); return b; }
    if (!strncmp(p, "/dev/", 5)) return p;
    if (!strncmp(p, "/app0", 5)) { snprintf(b, 1024, "%s%s", getenv("PS4APP"), p + 5); return b; }
    snprintf(b, 1024, "%s%s", r, p); return b;
}
#define P char pb[1024]; const char *q = MP(p, pb)
static int OF(int f) { int r = f & 3; if (f & 4) r |= O_NONBLOCK; if (f & 8) r |= O_APPEND; if (f & 0x200) r |= O_CREAT; if (f & 0x400) r |= O_TRUNC; if (f & 0x800) r |= O_EXCL; if (f & 0x20000) r |= O_DIRECTORY; if (f & 0x100000) r |= O_CLOEXEC; if (f & 0x100) r |= O_NOFOLLOW; if (f & ~0x120F0F) L("[emu] open flags raros 0x%X\n", f); return r; }
static int g_open(const char *p, int f, int m) { P; int r = open(q, OF(f), m & 0xFFFF); if (traza || (r < 0 && errno != ENOENT)) L("[emu] open %s 0x%X -> %d %s\n", p, f, r, r < 0 ? strerror(errno) : ""); return R(r); }
static int g_openat(int d, const char *p, int f, int m) { if (p[0] == '/') return g_open(p, f, m); return R(openat(d, p, OF(f), m)); }
struct bst { uint32_t dev, ino; uint16_t mode, nlink; uint32_t uid, gid, rdev; struct timespec a, m, c; int64_t size, blocks; uint32_t blksize, flags, gen; int32_t spare; struct timespec b; };
static int ST(struct stat *s, struct bst *o) { memset(o, 0, sizeof *o); o->dev = s->st_dev; o->ino = s->st_ino; o->mode = s->st_mode; o->nlink = s->st_nlink; o->a = s->st_atim; o->m = s->st_mtim; o->c = s->st_ctim; o->size = s->st_size; o->blocks = s->st_blocks; o->blksize = 16384; o->b = s->st_ctim; return 0; }
static int g_stat(const char *p, struct bst *o) { P; struct stat s; if (stat(q, &s)) return R(-1); return ST(&s, o); }
static int g_fstat(int f, struct bst *o) { struct stat s; if (fstat(f, &s)) return R(-1); return ST(&s, o); }
static int g_getdents(int fd, char *out, size_t n) {
    char in[4096]; long r = syscall(SYS_getdents64, fd, in, n / 2 < 4096 ? n / 2 : 4096); if (r <= 0) return R(r); char *o = out;
    for (long i = 0; i < r;) { struct dirent64 *d = (void *)(in + i); int l = strlen(d->d_name); int rl = (8 + l + 1 + 3) & ~3; *(uint32_t *)o = d->d_ino ? d->d_ino : 1; *(uint16_t *)(o + 4) = rl; o[6] = d->d_type; o[7] = l; memcpy(o + 8, d->d_name, l + 1); o += rl; i += d->d_reclen; }
    return o - out; }
static int g_access(const char *p, int m) { P; return R(access(q, m)); } static int g_mkdir(const char *p, int m) { P; return R(mkdir(q, m)); }
static int g_rmdir(const char *p) { P; return R(rmdir(q)); } static int g_unlink(const char *p) { P; struct stat s; if (!stat(q, &s) && S_ISDIR(s.st_mode)) { *g_error() = 1; return -1; } return R(unlink(q)); } static int g_trunc(const char *p, long n) { P; return R(truncate(q, n)); }
static int g_chdir(const char *p) { L("[emu] chdir %s\n", p); *g_error() = 22; return -1; }
static int g_rename(const char *p, const char *p2) { P; char b2[1024]; return R(rename(q, MP(p2, b2))); }
static long g_read(int f, void *b, size_t n) { return R(read(f, b, n)); } static long g_write(int f, const void *b, size_t n) { return R(write(f, b, n)); }
static long g_readv(int f, const struct iovec *v, int n) { return R(readv(f, v, n)); } static long g_writev(int f, const struct iovec *v, int n) { return R(writev(f, v, n)); }
static int g_close(int f) { return R(close(f)); } static long g_lseek(int f, long o, int w) { return R(lseek(f, o, w)); } static int g_ftrunc(int f, long n) { return R(ftruncate(f, n)); }
static int g_fsync(int f) { return R(fsync(f)); } static int g_dup(int f) { return R(dup(f)); } static int g_dup2(int a, int b) { return b == 2 ? 2 : R(dup2(a, b)); } static int g_pipe(int *f) { return R(pipe(f)); }
static int g_fcntl(int f, int c, long a) { if (c == 3) { int r = fcntl(f, F_GETFL); return (r & 3) | (r & O_APPEND ? 8 : 0) | (r & O_NONBLOCK ? 4 : 0); } if (c == 1 || c == 2 || c == 4) return 0; L("[emu] fcntl %d\n", c); *g_error() = 22; return -1; }
static int g_ioctl(int f, unsigned long c, void *a) { *g_error() = 25; return -1; }
static int g_nanosleep(const struct timespec *a, struct timespec *b) { return R(nanosleep(a, b)); }
// ---- memoria
static int g_mmap(void *a, size_t n, int pr, int fl, int fd, long off, void **out) { int f = fl & 0x1000 ? MAP_ANONYMOUS : 0; f |= fl & 1 ? MAP_SHARED : MAP_PRIVATE; if (fl & 0x10) f |= MAP_FIXED; void *r = mmap(a, n, pr & 7, f, f & MAP_ANONYMOUS ? -1 : fd, off); if (traza) L("[emu] mmap %zu -> %p\n", n, r); if (r == MAP_FAILED) return 0x8002000C; *out = r; return 0; }
static int g_munmap(void *a, size_t n) { return munmap(a, n) ? 0x80020016 : 0; }
static int g_reserve(void **a, size_t n, int f, size_t al) { *a = mmap(0, n, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0); return 0; }
static int g_sysflex(void **a, size_t n, int pr, int f, const char *nm) { if (getenv("SINFLEX") || (getenv("SINFLEX2") && !strcmp(nm, "MXV9 heap 2"))) return 0x8002000C; void *r = mmap(*a, n, 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | (f & 0x10 ? MAP_FIXED : 0), -1, 0); *a = r; return r == MAP_FAILED ? 0x8002000C : 0; }
static size_t dmem = 3072ul << 20, dused; static size_t g_dsize(void) { return dmem; } __attribute__((constructor)) static void g_dini(void) { const char *e = getenv("DMEM"); if (e) dmem = (size_t)atol(e) << 20; }
static int g_davail(long s, long e, size_t al, long *at, size_t *n) { *at = dused; *n = dmem - dused; return 0; }
static int g_dalloc(long s, long e, size_t n, size_t al, int t, long *at) { if (n > dmem - dused) return 0x80020023; *at = dused; dused += n; return 0; }
static int relro = 1; static int g_mprot(void *p, size_t n, int pr) { L("[emu] mprotect %p +0x%zx %d\n", p, n, pr); if (getenv("SINPARCHE")) return 0x8002000D; if ((uintptr_t)p == 0x800ac000) relro = !(pr & 2); return 0; }
static int g_qprot(void *p, void **a, void **b, int *pr) { uintptr_t x = (uintptr_t)p - 0x80000000; if (x >= 0xb4000) return 0x8002000D; *a = *b = p; *pr = x < 0xac000 ? 5 : relro ? 1 : 3; return 0; }
static int g_drel(long at, size_t n) { return 0; } static int g_kunmap(void *p, size_t n) { return munmap(p, n); }
static int g_dmap(void **a, size_t n, int pr, int f, long at, size_t al) { static uintptr_t bajo = 0x400000000; *a = mmap((void *)bajo, n, 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0); if (*a == MAP_FAILED) return 0x8002000C; bajo += (n + 0x1fffff) & ~0x1ffffful; return 0; }
static int g_flexa(size_t *n) { *n = 255ul << 20; return 0; } static int g_ok(void) { return 0; } static int g_m1(void) { *g_error() = 78; return -1; } static int g_one(void) { return 1; } static int g_pid(void) { return 77; }
// ---- hilos: en la consola cada objeto es un puntero (0 = inicializacion estatica)
static int type_of(void **a) { return a && *a ? *(int *)*a : 0; }
static int mx_init(void **m, void **a) { pthread_mutexattr_t t; pthread_mutexattr_init(&t); int k = type_of(a); pthread_mutexattr_settype(&t, k == 2 ? PTHREAD_MUTEX_RECURSIVE : k == 1 || k == 0 ? PTHREAD_MUTEX_ERRORCHECK : PTHREAD_MUTEX_NORMAL); pthread_mutex_t *p = malloc(sizeof *p); pthread_mutex_init(p, &t); *m = p; return 0; }
static pthread_mutex_t G = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t *mx(void **m) { if (__atomic_load_n(m, __ATOMIC_ACQUIRE) == 0) { pthread_mutex_lock(&G); if (!*m) { void *t = 0; mx_init(&t, 0); __atomic_store_n(m, t, __ATOMIC_RELEASE); } pthread_mutex_unlock(&G); } if ((uintptr_t)*m < 0x10000) { L("[emu] mutex invalido %p en %p\n", *m, m); } return *m; }
static int mx_lock(void **m) { int r = pthread_mutex_lock(mx(m)); if (r) L("[emu] mutex_lock %d\n", r); return E2(r); } static int mx_try(void **m) { int r = pthread_mutex_trylock(mx(m)); return r == EBUSY ? 16 : E2(r); }
static int mx_unlock(void **m) { int r = pthread_mutex_unlock(mx(m)); if (r) L("[emu] mutex_unlock %d\n", r); return E2(r); } static int mx_destroy(void **m) { if (*m) { pthread_mutex_destroy(*m); *m = 0; } return 0; }
static int ma_init(void **a) { int *p = calloc(1, 64); p[0] = 1; *a = p; return 0; } static int at_free(void **a) { *a = 0; return 0; } static int ma_set(void **a, int t) { if (t < 1 || t > 4) { L("[emu] tipo de mutex %d invalido\n", t); return 22; } *(int *)*a = t; return 0; }
static int cv_init(void **c, void *a) { pthread_cond_t *p = malloc(sizeof *p); pthread_cond_init(p, 0); *c = p; return 0; }
static pthread_cond_t *cv(void **c) { if (__atomic_load_n(c, __ATOMIC_ACQUIRE) == 0) { pthread_mutex_lock(&G); if (!*c) { void *t = 0; cv_init(&t, 0); __atomic_store_n(c, t, __ATOMIC_RELEASE); } pthread_mutex_unlock(&G); } return *c; }
static int cv_wait(void **c, void **m) { return E2(pthread_cond_wait(cv(c), mx(m))); } static int cv_tw(void **c, void **m, const struct timespec *t) { return E2(pthread_cond_timedwait(cv(c), mx(m), t)); }
static int cv_sig(void **c) { return pthread_cond_signal(cv(c)); } static int cv_bc(void **c) { return pthread_cond_broadcast(cv(c)); } static int cv_des(void **c) { *c = 0; return 0; }
static pthread_rwlock_t *rw(void **c) { if (__atomic_load_n(c, __ATOMIC_ACQUIRE) == 0) { pthread_mutex_lock(&G); if (!*c) { pthread_rwlock_t *t = malloc(sizeof *t); pthread_rwlock_init(t, 0); __atomic_store_n(c, (void *)t, __ATOMIC_RELEASE); } pthread_mutex_unlock(&G); } return *c; }
static int rw_r(void **c) { return E2(pthread_rwlock_rdlock(rw(c))); } static int rw_w(void **c) { return E2(pthread_rwlock_wrlock(rw(c))); } static int rw_u(void **c) { return E2(pthread_rwlock_unlock(rw(c))); }
struct at { size_t size; void *addr; int det; };
static int at_init(void **a) { struct at *p = calloc(1, 256); p->size = 65536; *a = p; return 0; } static int at_gs(void **a, size_t *s) { *s = ((struct at *)*a)->size; return 0; } static int at_ss(void **a, size_t s) { if (s < 16384) return 22; ((struct at *)*a)->size = s; return 0; }
static int at_stk(void **a, void *p, size_t s) { ((struct at *)*a)->addr = p; ((struct at *)*a)->size = s; return 0; } static int at_det(void **a, int d) { ((struct at *)*a)->det = d; return 0; }
struct go { void *(*f)(void *); void *a; }; static void sigstk(void) { stack_t s = { .ss_sp = malloc(65536), .ss_size = 65536 }; sigaltstack(&s, 0); }
extern pthread_t hprin; static int nh;
static void *tramp(void *x) { if (!nh++) hprin = pthread_self(); struct go g = *(struct go *)x; free(x); tls_init(); sigstk(); return g.f(g.a); }
static int th_new(pthread_t *t, void **a, void *(*f)(void *), void *x) { pthread_attr_t h; pthread_attr_init(&h); struct at d = { 65536 }; if (a) d = *(struct at *)*a; if (d.addr) pthread_attr_setstack(&h, d.addr, d.size); else pthread_attr_setstacksize(&h, d.size < 65536 ? 65536 : d.size); if (d.det == 1) pthread_attr_setdetachstate(&h, PTHREAD_CREATE_DETACHED); struct go *g = malloc(sizeof *g); g->f = f; g->a = x; int r = pthread_create(t, &h, tramp, g); L("[emu] hilo nuevo, pila %zu KiB -> %d\n", d.size >> 10, r); return E2(r); }
static int g_join(pthread_t t, void **r) { return E2(pthread_join(t, r)); } static int g_detach(pthread_t t) { return E2(pthread_detach(t)); }
static int k_new(int *k, void (*d)(void *)) { pthread_key_t h; int r = pthread_key_create(&h, d); *k = h; return E2(r); } static void *k_get(int k) { return pthread_getspecific(k); } static int k_set(int k, void *v) { return E2(pthread_setspecific(k, v)); } static int k_del(int k) { return pthread_key_delete(k); }
static int g_once(int *o, void (*f)(void)) { static pthread_mutex_t rec = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP; if (__atomic_load_n(o, __ATOMIC_ACQUIRE) == 1) return 0; pthread_mutex_lock(&rec); if (*o != 1) { f(); __atomic_store_n(o, 1, __ATOMIC_RELEASE); } pthread_mutex_unlock(&rec); return 0; }
static void g_name(pthread_t t, const char *n) { L("[emu] hilo se llama %s\n", n); }
// ---- tiempo, modulos
static int g_clock(int id, struct timespec *t) { return clock_gettime(id == 0 ? CLOCK_REALTIME : id == 2 ? CLOCK_PROCESS_CPUTIME_ID : CLOCK_MONOTONIC, t); }
static uint64_t g_ptime(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000ull + t.tv_nsec / 1000; } static int g_usleep(unsigned u) { usleep(u); return 0; }
static const char *g_word(void) { return "azar"; }
static const char *mods[64]; static int nm = 1;
static long g_load(const char *p, size_t n, const void *a, uint32_t f, void *o, int *r) { if (!strncmp(p, "/app0", 5)) { char b[1024]; if (access(MP(p, b), F_OK)) return (int)0x80020002; } mods[nm] = strdup(p); if (r) *r = 0; return nm++; }
static int g_minfo(int h, uint8_t *m) { extern int nmods_r; if (!getenv("REAL") || h < 0 || h >= nm || !strstr(mods[h], "Piglet")) return 0x80020003; memset(m + 8, 0, 0x158); strcpy((char *)m + 8, "libScePigletv2VSH.sprx"); *(uint64_t *)(m + 0x108) = 0x80000000; *(uint32_t *)(m + 0x110) = 0xa961c; *(int *)(m + 0x114) = 5; *(int *)(m + 0x148) = 3; return 0; }
static int g_notify(int d, const char *q, size_t n, int b) { L("[AVISO EN PANTALLA] %s\n", q + 45); return 0; }
static int g_loadexec(const char *p, void *a) { L("[emu] LoadExec(%s): fin ordenado\n", p); _exit(0); } static void g_exit(int c) { L("[emu] _exit(%d)\n", c); _exit(c); }
static int g_raise(int s) { L("[emu] raise(%d): el programa se aborta\n", s); raise(SIGABRT); return 0; }
static void (*gh[64])(int, void *, void *); static int g_sigaction(int s, const void **a, void *o) { if (a && s < 64) gh[s] = (void *)a[0]; return 0; }
static int g_utimes(const char *p, const struct timeval *t) { P; return utimes(q, t) ? 0x80020000 | errno : 0; } static int g_tid(void) { return syscall(SYS_gettid); }
// ---- mando, sonido, usuario
static int g_user(int *u) { *u = 0x10000001; return 0; }
static int g_pad(int h, uint8_t *d) { memset(d, 0, 0x78); d[4] = d[5] = d[6] = d[7] = 128; FILE *f = fopen("/tmp/ps4/botones", "r"); if (f) { unsigned b = 0, p[4]; if (fscanf(f, "%x", &b) == 1) *(uint32_t *)d = b; if (fscanf(f, "%u %u %u %u", p, p + 1, p + 2, p + 3) == 4) for (int i = 0; i < 4; i++) d[4 + i] = p[i]; fclose(f); } d[8] = (d[1] & 1) ? 255 : 0; d[9] = (d[1] & 2) ? 255 : 0; d[CONN] = 1; return 0; }
static int g_aout(int h, const void *p) { if (p) usleep(5300); return 0; }
// ---- EGL
static EGLDisplay dpy; static void *gles;
static EGLDisplay e_disp(void *x) { if (dpy) return dpy; PFNEGLGETPLATFORMDISPLAYEXTPROC f = (void *)eglGetProcAddress("eglGetPlatformDisplayEXT"); return dpy = f(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, 0); }
static EGLBoolean e_cfg(EGLDisplay d, const EGLint *a, EGLConfig *c, EGLint n, EGLint *k) { EGLint b[64]; int i = 0; for (; a[i] != EGL_NONE; i += 2) { b[i] = a[i]; b[i + 1] = a[i] == EGL_SURFACE_TYPE ? EGL_PBUFFER_BIT : a[i + 1]; } b[i] = EGL_NONE; return eglChooseConfig(d, b, c, n, k); }
static EGLSurface e_win(EGLDisplay d, EGLConfig c, void *w, const EGLint *a) { EGLint b[] = { EGL_WIDTH, 1920, EGL_HEIGHT, 1080, EGL_NONE }; return eglCreatePbufferSurface(d, c, b); }
static EGLBoolean e_swap(EGLDisplay d, EGLSurface s) { static int n; n++; if (n < 3 || !(n % 50)) L("[emu] cuadro %d\n", n); if (!access("/tmp/ps4/foto", F_OK)) { unlink("/tmp/ps4/foto"); static uint8_t px[1920 * 1080 * 4]; ((void (*)(int, int, int, int, unsigned, unsigned, void *))dlsym(gles, "glReadPixels"))(0, 0, 1920, 1080, 0x1908, 0x1401, px); FILE *f = fopen("/tmp/ps4/foto.ppm", "wb"); fprintf(f, "P6 1920 1080 255\n"); for (int y = 1079; y >= 0; y--) for (int x = 0; x < 1920; x++) fwrite(px + (y * 1920 + x) * 4, 1, 3, f); fclose(f); rename("/tmp/ps4/foto.ppm", "/tmp/ps4/lista.ppm"); } return eglSwapBuffers(d, s); }
extern void *emu_proc(const char *) __attribute__((weak)); 
static void *e_proc(const char *n) { return emu_proc ? emu_proc(n) : (void *)eglGetProcAddress(n); }
void *SDL_GL_GetProcAddress(const char *n) { void *p = dlsym(gles, n); return p ? p : (void *)eglGetProcAddress(n); }
static int g_dlsym(int m, const char *n, void **o);
static int ime_n; static uint16_t *ime_t; static int f_sysm(int id) { L("[emu] sysmodule 0x%X\n", id); if (getenv("IMEBOOM")) *(volatile int *)8 = 1; return 0; }
static int f_imei(uint8_t *s, void *x) { for (int i = 0; i < 0x60; i += 8) { uint64_t v = *(uint64_t *)(s + i); if (v > 0x100000 && i >= 0x28 && !ime_t) { uint16_t *q = (void *)v; if (!q[0]) ime_t = q; } } L("[emu] teclado abierto, texto en %p\n", ime_t); ime_n = 0; return 0; }
static int f_imes(void) { if (++ime_n < 60) return 1; if (ime_n == 60 && ime_t) { const char *k = "Vivec"; for (int i = 0; i < 6; i++) ime_t[i] = k[i]; } return 2; } static int f_imer(int *r) { r[0] = 0; return 0; } static int f_imet(void) { ime_t = 0; L("[emu] teclado cerrado\n"); return 0; }
static const struct { const char *n; void *f; } T[] = {

#define X(a, b) { #a, (void *)b },
X(__error, g_error) X(__pthread_cleanup_pop_imp, g_ok) X(__pthread_cleanup_push_imp, g_ok) X(_dup2, g_dup2) X(_exit, g_exit) X(_fcntl, g_fcntl) X(_fstat, g_fstat) X(_ioctl, g_ioctl) X(_nanosleep, g_nanosleep) X(_open, g_open) X(_openat, g_openat)
X(_read, g_read) X(read, g_read) X(_readv, g_readv) X(_write, g_write) X(write, g_write) X(_writev, g_writev) X(access, g_access) X(chdir, g_chdir) X(close, g_close) X(dup, g_dup) X(fchmod, g_ok) X(fsync, g_fsync) X(ftruncate, g_ftrunc) X(getdents, g_getdents)
X(geteuid, g_one) X(getgid, g_one) X(getuid, g_one) X(getpid, g_pid) X(getrlimit, g_m1) X(cpuset_getaffinity, g_m1) X(lseek, g_lseek) X(madvise, g_ok) X(mkdir, g_mkdir) X(pipe, g_pipe) X(poll, poll) X(raise, g_raise) X(rename, g_rename) X(rmdir, g_rmdir) X(stat, g_stat) X(truncate, g_trunc) X(unlink, g_unlink) X(sigaction, g_sigaction) X(pthread_sigmask, g_ok)
X(pthread_attr_destroy, at_free) X(pthread_attr_getstacksize, at_gs) X(pthread_attr_init, at_init) X(pthread_attr_setdetachstate, at_det) X(pthread_attr_setstack, at_stk) X(pthread_attr_setstacksize, at_ss) X(pthread_cond_broadcast, cv_bc) X(pthread_cond_destroy, cv_des) X(pthread_cond_init, cv_init) X(pthread_cond_signal, cv_sig) X(pthread_cond_timedwait, cv_tw) X(pthread_cond_wait, cv_wait)
X(pthread_create, th_new) X(pthread_detach, g_detach) X(pthread_join, g_join) X(pthread_getconcurrency, g_ok) X(pthread_setconcurrency, g_ok) X(pthread_getschedparam, g_ok) X(pthread_setschedparam, g_ok) X(pthread_getspecific, k_get) X(pthread_setspecific, k_set) X(pthread_key_create, k_new) X(pthread_key_delete, k_del) X(pthread_mutex_destroy, mx_destroy) X(pthread_mutex_init, mx_init) X(pthread_mutex_lock, mx_lock) X(pthread_mutex_trylock, mx_try) X(pthread_mutex_unlock, mx_unlock) X(pthread_mutexattr_destroy, at_free) X(pthread_mutexattr_init, ma_init) X(pthread_mutexattr_settype, ma_set)
X(pthread_once, g_once) X(pthread_rwlock_rdlock, rw_r) X(pthread_rwlock_wrlock, rw_w) X(pthread_rwlock_unlock, rw_u) X(pthread_self, pthread_self) X(pthread_set_name_np, g_name) X(pthread_setcancelstate, g_ok) X(pthread_setcanceltype, g_ok) X(pthread_testcancel, g_ok) X(sched_yield, sched_yield) X(sched_get_priority_max, g_ok) X(sched_get_priority_min, g_ok)
X(sceAudioOutClose, g_ok) X(sceAudioOutInit, g_ok) X(sceAudioOutOpen, g_one) X(sceAudioOutOutput, g_aout) X(sceKernelAllocateDirectMemory, g_dalloc) X(sceKernelAvailableDirectMemorySize, g_davail) X(sceKernelClockGettime, g_clock) X(sceKernelDlsym, g_dlsym) X(sceKernelGetDirectMemorySize, g_dsize) X(sceKernelGetFsSandboxRandomWord, g_word) X(sceKernelGetProcessTime, g_ptime) X(sceKernelLoadStartModule, g_load) X(sceKernelMapDirectMemory, g_dmap) X(sceKernelGetModuleInfo, g_minfo) X(sceKernelMprotect, g_mprot) X(sceKernelQueryMemoryProtection, g_qprot) X(sceKernelReleaseDirectMemory, g_drel) X(sceKernelMunmap, g_kunmap) X(sceKernelMapNamedSystemFlexibleMemory, g_sysflex) X(sceKernelMmap, g_mmap) X(sceKernelMunmap, g_munmap) X(sceKernelReleaseDirectMemory, g_ok) X(sceKernelReserveVirtualRange, g_reserve) X(sceKernelSendNotificationRequest, g_notify) X(sceKernelUsleep, g_usleep) X(sceKernelUtimes, g_utimes) X(pthread_getthreadid_np, g_tid) X(sceKernelAvailableFlexibleMemorySize, g_flexa)
X(scePadGetHandle, g_one) X(scePadInit, g_ok) X(scePadOpen, g_one) X(scePadReadState, g_pad) X(scePadSetProcessPrivilege, g_ok) X(scePadSetVibration, g_vib) X(scePadSetLightBar, g_luz) X(scePigletSetConfigurationVSH, g_one) X(scePigletSetShaderCacheConfiguration, g_one) X(sceSystemServiceParamGetInt, g_param) X(sceSystemServiceHideSplashScreen, g_ok) X(sceSystemServiceLoadExec, g_loadexec) X(sceUserServiceGetForegroundUser, g_user) X(sceUserServiceGetInitialUser, g_user) X(sceUserServiceInitialize, g_ok)
X(sceSysmoduleLoadModule, f_sysm) X(sceCommonDialogInitialize, g_ok) X(sceImeDialogInit, f_imei) X(sceImeDialogGetStatus, f_imes) X(sceImeDialogGetResult, f_imer) X(sceImeDialogTerm, f_imet) X(sceKernelInstallExceptionHandler, g_ok) X(eglBindAPI, eglBindAPI) X(eglChooseConfig, e_cfg) X(eglCreateContext, eglCreateContext) X(eglCreateWindowSurface, e_win) X(eglGetDisplay, e_disp) X(eglGetError, eglGetError) X(eglGetProcAddress, e_proc) X(eglInitialize, eglInitialize) X(eglMakeCurrent, eglMakeCurrent) X(eglSwapBuffers, e_swap) X(eglSwapInterval, g_one)
};
extern void *real_exp(const char *); extern void reales_cargar(void); static int REAL; extern unsigned long pm_dw, pm_draw, pm_subs;
extern void *contada(const char *); extern void cuentas(int);
static double ahora(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
/* CARGA=1: /tmp/ps4/carga tiene "cpu gpu" en ms; el gasto de grafica se escala con los pixeles que dibuja el juego */
static int s_vw, s_vh; static void r_vp(int x, int y, int w, int h) { if (w > 900 && w < 1920 && abs(w * 9 - h * 16) < 40 && w > s_vw) { s_vw = w; s_vh = h; } ((void (*)(int, int, int, int))real_exp("glViewport"))(x, y, w, h); }
static void carga(void) { static int n; static float c, g; static double antes; if (n++ % 30 == 0) { FILE *f = fopen("/tmp/ps4/carga", "r"); if (f) { if (fscanf(f, "%f %f", &c, &g) != 2) c = g = 0; fclose(f); } } float p = s_vw ? s_vw * (float)s_vh / (1920.f * 1080) : 1; s_vw = 0; float ms = c > g * p ? c : g * p; double t = ahora(); if (t - antes < ms) usleep((ms - (t - antes)) * 1000); antes = ahora(); }
static EGLBoolean r_swap(void *d, void *s) { if (getenv("CARGA")) carga(); static int n; static double t0; static unsigned long dr, dw; int r = ((int (*)(void *, void *))real_exp("eglSwapBuffers"))(d, s); double t = ahora(); n++; if (n == 5 && getenv("BANCO")) { extern void banco(void); banco(); _exit(0); } if (n == 600 && getenv("BANCO2")) { extern void banco2(void); banco2(); _exit(0); } int k = getenv("CADA") ? atoi(getenv("CADA")) : 50; if (n < 4 || n % k == 0) { L("[real] cuadro %d: %.1f ms, %lu dibujos, %lu KiB de comandos%s\n", n, (t - t0) / (n < 4 ? 1 : k), (pm_draw - dr) / (n < 4 ? 1 : k), (pm_dw - dw) / 256 / (n < 4 ? 1 : k), r ? "" : " ERROR"); if (getenv("CUENTA") && n >= 4) cuentas(k); t0 = t; dr = pm_draw; dw = pm_dw; } if (t0 == 0) t0 = t; return r; }
void *hallar_k(const char *n) { for (size_t i = 0; i < sizeof T / sizeof *T; i++) if (!strcmp(T[i].n, n)) return T[i].f; return 0; }
static void *hallar(const char *n) { if (REAL && (!strncmp(n, "gl", 2) || !strncmp(n, "egl", 3) || !strncmp(n, "scePiglet", 9))) return !strcmp(n, "eglSwapBuffers") ? (void *)r_swap : !strcmp(n, "glViewport") && getenv("CARGA") ? (void *)r_vp : getenv("CUENTA") ? contada(n) : real_exp(n); for (size_t i = 0; i < sizeof T / sizeof *T; i++) if (!strcmp(T[i].n, n)) return T[i].f; if (!strncmp(n, "gl", 2)) return e_proc(n) ?: dlsym(gles, n); return 0; }
static int g_dlsym(int m, const char *n, void **o) { void *f = hallar(n); if (!f && !strncmp(n, "gl", 2)) f = e_proc(n); if (!f) L("[emu] dlsym %s (%s): no esta\n", n, m < 64 && m > 0 ? mods[m] : "?"); *o = f; return f ? 0 : (int)0x80020003; }
static void falta(const char *n) { L("[emu] LLAMO A UNA FUNCION SIN IMITAR: %s\n", n); raise(SIGSEGV); }
static void *stub(const char *n) { static uint8_t *p; if (!p) p = mmap(0, 65536, 7, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); uint8_t *s = p; *p++ = 0x48; *p++ = 0xBF; memcpy(p, &n, 8); p += 8; *p++ = 0x48; *p++ = 0xB8; void *f = falta; memcpy(p, &f, 8); p += 8; *p++ = 0xFF; *p++ = 0xD0; return s; }
static int sse4a(ucontext_t *u) { uint8_t *p = (void *)u->uc_mcontext.gregs[REG_RIP]; int f2 = *p == 0xF2; if (*p != 0x66 && !f2) return 0; p++; int rex = 0; if ((*p & 0xF0) == 0x40) rex = *p++; if (p[0] != 0x0F || (p[1] & ~1) != 0x78) return 0; int im = p[1] == 0x78; uint8_t m = p[2]; if (m < 0xC0) return 0; int reg = (m >> 3 & 7) | (rex & 4) << 1, rm = (m & 7) | (rex & 1) << 3; p += 3;
    uint64_t *x = (void *)u->uc_mcontext.fpregs->_xmm; uint64_t *d, src, k; if (f2 || !im) d = x + reg * 2, src = x[rm * 2], k = f2 ? x[rm * 2 + 1] : x[rm * 2]; else d = x + rm * 2; int len, ix; if (im) len = p[0] & 63, ix = p[1] & 63, p += 2; else len = k & 63, ix = k >> 8 & 63; uint64_t mk = len ? (1ull << len) - 1 : ~0ull;
    if (f2) d[0] = (d[0] & ~(mk << ix)) | (src & mk) << ix; else d[0] = d[0] >> ix & mk; u->uc_mcontext.gregs[REG_RIP] = (long)p; return 1; }
static void cae(int s, siginfo_t *i, void *c) { if (s == SIGILL && sse4a(c)) return; greg_t *r = ((ucontext_t *)c)->uc_mcontext.gregs; uintptr_t b = (uintptr_t)base; L("\n[CAIDA] senal %d, direccion %p, rip %llx (0x%llx) rax %llx rdi %llx rsi %llx rsp %llx\n", s, i->si_addr, r[REG_RIP], r[REG_RIP] - b, r[REG_RAX], r[REG_RDI], r[REG_RSI], r[REG_RSP]);
    L("PILA 0x%llx", r[REG_RIP] - b); uintptr_t ret = *(uintptr_t *)r[REG_RSP]; if (ret - b < total) L(" 0x%lx", ret - b); uintptr_t *f = (void *)r[REG_RBP]; for (int k = 0; k < 40 && (uintptr_t)f > 0x10000 && !((uintptr_t)f & 7); k++) { uintptr_t a = f[1]; if (a - b < total) L(" 0x%lx", a - b); uintptr_t *n = (void *)f[0]; if (n <= f) break; f = n; } L("\n"); int k = s == SIGBUS ? 10 : s; if (gh[k] > (void *)1) { void (*q)(int, void *, void *) = gh[k]; gh[k] = 0; long inf[16] = { s }, u[80] = { 0 }; q(k, inf, u); } _exit(139); }
static uint32_t mues[1 << 18]; static volatile int nmu; static void prof(int s, siginfo_t *i, void *c) { greg_t *r = ((ucontext_t *)c)->uc_mcontext.gregs; int k = __sync_fetch_and_add(&nmu, 1); if (k < (1 << 18)) { uintptr_t a = r[REG_RIP]; mues[k] = a - (uintptr_t)base < total ? a - (uintptr_t)base : a >= 0x80000000 && a < 0x90000000 ? a : 1; } }
static void volcar(int s) { FILE *f = fopen("/tmp/ps4/perfil.txt", "w"); for (int i = 0; i < nmu && i < (1 << 18); i++) fprintf(f, "%x\n", mues[i]); fclose(f); nmu = 0; L("[real] perfil guardado\n"); }
static void *relojp(void *x) { for (;;) { usleep(1000); if (!access("/tmp/ps4/medir", F_OK)) { extern pthread_t hprin; static int tid = -1; if (tid < 0) { FILE *f = fopen("/tmp/ps4/medir", "r"); tid = 0; if (f) { fscanf(f, "%d", &tid); fclose(f); } } if (tid) syscall(SYS_tgkill, getpid(), tid, SIGPROF); else pthread_kill(hprin, SIGPROF); } else if (nmu) volcar(0); } }
pthread_t hprin; struct ini { void *entry; long *st; };
static void *principal(void *x) { struct ini *n = x; tls_init(); sigstk(); void *e = n->entry; long *st = n->st; __asm__ volatile("mov %0,%%rdi; mov %1,%%rsp; xor %%ebp,%%ebp; push $0; jmp *%2" : : "r"(st), "r"(((uintptr_t)st - 64) & ~15ul), "r"(e) : "rdi"); return 0; }
int main(int c, char **v) {
    REAL = getenv("REAL") != 0; if (REAL) reales_cargar();
    traza = getenv("TRAZA") != 0; gles = dlopen("libGLESv2.so.2", RTLD_NOW); int fd = open(v[1], O_RDONLY); struct stat s; fstat(fd, &s); uint8_t *f = mmap(0, s.st_size, PROT_READ, MAP_PRIVATE, fd, 0); Elf64_Ehdr *h = (void *)f; Elf64_Phdr *p = (void *)(f + h->e_phoff); Elf64_Dyn *d = 0;
    for (int i = 0; i < h->e_phnum; i++) if (p[i].p_type == PT_LOAD && p[i].p_vaddr + p[i].p_memsz > total) total = p[i].p_vaddr + p[i].p_memsz;
    base = mmap((void *)0x1000000000, total + 65536, 7, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    for (int i = 0; i < h->e_phnum; i++) { if (p[i].p_type == PT_LOAD) memcpy(base + p[i].p_vaddr, f + p[i].p_offset, p[i].p_filesz); if (p[i].p_type == PT_TLS) { tdata = base + p[i].p_vaddr; tdata_n = p[i].p_filesz; tls_mem = p[i].p_memsz; } if (p[i].p_type == PT_DYNAMIC) d = (void *)(base + p[i].p_vaddr); }
    if (((tls_mem + 7) & ~7ul) > TLSN) { L("TLS de %zu: recompilar con -DTLSN\n", tls_mem); return 1; }
    base_inv = base;
    Elf64_Rela *ra = 0, *jm = 0; size_t rn = 0, jn = 0; Elf64_Sym *sy = 0; char *str = 0; for (; d->d_tag; d++) switch (d->d_tag) { case DT_RELA: ra = (void *)(base + d->d_un.d_ptr); break; case DT_RELASZ: rn = d->d_un.d_val / 24; break; case DT_JMPREL: jm = (void *)(base + d->d_un.d_ptr); break; case DT_PLTRELSZ: jn = d->d_un.d_val / 24; break; case DT_SYMTAB: sy = (void *)(base + d->d_un.d_ptr); break; case DT_STRTAB: str = (void *)(base + d->d_un.d_ptr); break; }
    for (int k = 0; k < 2; k++) { Elf64_Rela *r = k ? jm : ra; for (size_t i = 0; i < (k ? jn : rn); i++, r++) { uint64_t *w = (void *)(base + r->r_offset); int t = ELF64_R_TYPE(r->r_info); if (t == R_X86_64_RELATIVE) { *w = (uint64_t)base + r->r_addend; continue; } Elf64_Sym *q = sy + ELF64_R_SYM(r->r_info); const char *n = str + q->st_name; void *a = q->st_shndx ? base + q->st_value : hallar(n); if (!a) { L("[emu] sin imitar: %s\n", n); a = stub(n); } *w = (uint64_t)a + (t == R_X86_64_64 ? r->r_addend : 0); } }
    for (int i = 0; i < h->e_phnum; i++) if (p[i].p_type == PT_LOAD) { uintptr_t a = (uintptr_t)base + p[i].p_vaddr, e = a + p[i].p_memsz; a &= ~4095ul; if (p[i].p_flags & PF_W) mprotect((void *)a, e - a, 3); }
    struct sigaction sa = { .sa_sigaction = cae, .sa_flags = SA_SIGINFO | SA_ONSTACK }; int ss[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP }; for (int i = 0; i < 6; i++) sigaction(ss[i], &sa, 0);
    { struct sigaction q = { .sa_sigaction = prof, .sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESTART }; sigaction(SIGPROF, &q, 0); if (getenv("PERFIL")) { pthread_t h; pthread_create(&h, 0, relojp, 0); } }
    size_t sz = 2 << 20; char *stk = mmap(0, sz, 3, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); long *a = (long *)(stk + sz - 4096); static char nom[] = "eboot.bin"; a[0] = 1; a[1] = (long)nom; a[2] = 0; a[3] = 0;
    struct ini n = { base + h->e_entry, a }; pthread_attr_t t; pthread_attr_init(&t); pthread_attr_setstack(&t, stk, sz); pthread_t th; static struct ini nn; nn = n; char *stk2 = mmap(0, sz, 3, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); pthread_attr_setstack(&t, stk2, sz); pthread_create(&th, &t, principal, &nn); for (;;) pause(); }
