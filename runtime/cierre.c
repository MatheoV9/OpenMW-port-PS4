// PS4: si el programa se cae, deja en /data/openmw/cierre.log donde fue. Autor: MXV9
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
struct Accion { void (*fn)(int, void *, void *); int flags; uint32_t mask[4]; }; // disposicion de la consola
extern int sigaction(int, const void *, void *); extern void PS4_Notify(const char *);
extern char __text_start[] __attribute__((weak)); extern int _start(void); extern char _fini[]; extern int64_t _write(int, const void *, size_t);
#define BASE ((uintptr_t)&_start)
int PS4_HuboCierre; extern int rename(const char *, const char *); extern int sceKernelGetModuleList(int *, size_t, size_t *), sceKernelGetModuleInfo(int, void *);
int PS4_FdRegistro = -1; int PS4_Vigia[2] = { -1, -1 }; // archivo de ps4.log y resultado de instalar el detector
extern int sceKernelInstallExceptionHandler(int, void (*)(int, void *));
static int fd = -1; static char b[256]; static int n;
static void t(const char *s) { while (*s && n < 250) b[n++] = *s++; }
static void h(uint64_t v) { t("0x"); int k = 60; while (k && !(v >> k)) k -= 4; for (; k >= 0; k -= 4) b[n++] = "0123456789abcdef"[(v >> k) & 15]; }
static void fin(void) { b[n++] = '\n'; if (fd >= 0) _write(fd, b, n); if (PS4_FdRegistro >= 0) _write(PS4_FdRegistro, b, n); n = 0; }
static volatile int ya;
static const int sig[] = { 4, 5, 6, 8, 10, 11, 12 };
static void cayo(int s, void *info, void *uc) {
    struct Accion d; memset(&d, 0, sizeof d); for (unsigned i = 0; i < 7; i++) sigaction(sig[i], &d, 0);
    if (__atomic_exchange_n(&ya, 1, __ATOMIC_ACQ_REL)) return;
    fd = open("/data/openmw/cierre.log", O_WRONLY | O_CREAT | O_TRUNC, 0666);
    PS4_Notify("OpenMW se cerro por un error / OpenMW crashed. Logs: /data/openmw/cierre.log, ps4.log");
    if (fd >= 0 || PS4_FdRegistro >= 0) {
        t("[CAIDA] senal "); h(s); t(" base "); h(BASE); t(" version 1.07"); fin();
        if (info) { const uint64_t *q = info; t("info"); for (int i = 0; i < 8; i++) { t(" "); h(q[i]); } fin(); }
        if (uc) { const uint64_t *q = uc; for (int i = 0; i < 64; i += 8) { t("reg "); h(i * 8); t(":"); for (int j = 0; j < 8; j++) { t(" "); h(q[i + j]); } fin(); } }
        if (fd >= 0) fsync(fd); if (PS4_FdRegistro >= 0) fsync(PS4_FdRegistro); // lo anterior ya queda guardado aunque falle leer la pila
        uintptr_t ini = BASE & ~0xFFFFull, *sp = (uintptr_t *)((uintptr_t)__builtin_frame_address(0) & ~7ull); (void)ini;
        for (int i = 0, k = 0; i < 1500 && k < 160; i++) if (sp[i] - (BASE - 0x3000000) < 0x6000000) { t(k % 8 ? " " : "pila "); h(sp[i] - BASE); if (++k % 8 == 0) fin(); }
        fin();
        static int m[256]; size_t c = 0; static uint8_t mi[0x160]; // donde quedo cada modulo de la consola
        if (sceKernelGetModuleList(m, 256, &c) == 0) for (size_t i = 0; i < c && i < 256; i++) { memset(mi, 0, sizeof mi); *(uint64_t *)mi = sizeof mi;
            if (sceKernelGetModuleInfo(m[i], mi) == 0) { mi[8 + 60] = 0; t("mod "); h(*(uint64_t *)(mi + 0x108)); t(" "); h(*(uint32_t *)(mi + 0x110)); t(" "); t((char *)mi + 8); fin(); } }
        if (fd >= 0) close(fd);
    }
}
static void cayo2(int s, void *uc) { cayo(s, 0, uc); }
__attribute__((constructor(102))) static void vigilar(void) {
    mkdir("/data/openmw", 0777); PS4_HuboCierre = rename("/data/openmw/cierre.log", "/data/openmw/cierre-anterior.log") == 0;
    struct Accion a; memset(&a, 0, sizeof a); a.fn = cayo; a.flags = 0x40; memset(a.mask, 0, sizeof a.mask);
    int mal = 0; for (unsigned i = 0; i < 7; i++) mal += sigaction(sig[i], &a, 0) != 0;
    PS4_Vigia[0] = mal;
    if (mal) { static const int k[] = { 4, 8, 10, 11 }; for (int i = 0; i < 4; i++) PS4_Vigia[1] = sceKernelInstallExceptionHandler(k[i], cayo2); }
}
