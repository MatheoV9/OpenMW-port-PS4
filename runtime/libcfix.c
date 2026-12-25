// PS4: la libc del SDK trae funciones que siempre fallan (lstat, readlink, dup3, unlinkat, utimensat) u otras que
// suponen Linux (remove, readdir con un buffer chico, cantidad de nucleos). Aca van versiones que andan. Autor: MXV9
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <unistd.h>
#include <stdarg.h>
extern int _dup2(int, int); extern int pthread_getthreadid_np(void); extern int sceKernelUtimes(const char *, const struct timeval *);
int dup3(int a, int b, int fl) { (void)fl; if (a == b) { errno = EINVAL; return -1; } return _dup2(a, b); }
int __dup3(int a, int b, int fl) { return dup3(a, b, fl); }
// En /data y /app0 no hay enlaces simbolicos.
int lstat(const char *restrict p, struct stat *restrict s) { return stat(p, s); }
__typeof__(lstat) lstat64_ __asm__("lstat64") __attribute__((alias("lstat")));
ssize_t readlink(const char *restrict p, char *restrict b, size_t n) { (void)b; (void)n; struct stat s; if (stat(p, &s)) return -1; errno = EINVAL; return -1; }
int fstatat(int d, const char *restrict p, struct stat *restrict s, int fl) { (void)fl; if (d == AT_FDCWD || p[0] == '/') return stat(p, s); errno = ENOSYS; return -1; }
__typeof__(fstatat) fstatat64_ __asm__("fstatat64") __attribute__((alias("fstatat")));
int remove(const char *p) { struct stat s; if (stat(p, &s)) return -1; return S_ISDIR(s.st_mode) ? rmdir(p) : unlink(p); }
int utimensat(int d, const char *p, const struct timespec t[2], int fl) {
    (void)fl; if (!p || (d != AT_FDCWD && p[0] != '/')) { errno = ENOSYS; return -1; }
    struct timeval v[2]; for (int i = 0; t && i < 2; i++) { v[i].tv_sec = t[i].tv_sec; v[i].tv_usec = t[i].tv_nsec / 1000; }
    int r = sceKernelUtimes(p, t ? v : 0); if (r < 0) { errno = r & 0xFF; return -1; } return 0;
}
// libc++abi solo la usa para saber que hilo es: si siempre da lo mismo, dos hilos a la vez hacen abortar el programa.
long syscall(long n, ...) { if (n == SYS_gettid) return pthread_getthreadid_np(); errno = ENOSYS; return -1; }
int __wrap_cpuset_getaffinity(int a, int b, long c, size_t n, unsigned char *set) { (void)a; (void)b; (void)c; if (!n) return -1; memset(set, 0, n); set[0] = 0x3F; return 0; }
// Carpetas: buffer grande (algunas particiones no aceptan pedidos chicos) y se saltean las entradas borradas.
struct __dirstream { long tell; int fd, pos, end, err; char buf[65536] __attribute__((aligned(16))); };
DIR *fdopendir(int fd) { struct stat s; if (fstat(fd, &s)) return 0; if (!S_ISDIR(s.st_mode)) { errno = ENOTDIR; return 0; } DIR *d = malloc(sizeof *d); if (!d) return 0; d->tell = 0; d->fd = fd; d->pos = d->end = 0; return d; }
DIR *opendir(const char *p) { int fd = open(p, O_RDONLY | O_DIRECTORY, 0); if (fd < 0) return 0; DIR *d = fdopendir(fd); if (!d) { int e = errno; close(fd); errno = e; } return d; }
int closedir(DIR *d) { int r = close(d->fd); free(d); return r; }
int dirfd(DIR *d) { return d->fd; }
struct dirent *readdir(DIR *d) {
    for (;;) {
        if (d->pos >= d->end) { int e = errno, n = getdents(d->fd, (void *)d->buf, sizeof d->buf); if (n <= 0) { if (n == 0) errno = e; return 0; } d->end = n; d->pos = 0; }
        struct dirent *x = (void *)(d->buf + d->pos); if (x->d_reclen < 8) { d->pos = d->end; continue; }
        d->pos += x->d_reclen; if (x->d_fileno) return x;
    }
}
__typeof__(readdir) readdir64_ __asm__("readdir64") __attribute__((alias("readdir")));
void rewinddir(DIR *d) { lseek(d->fd, 0, SEEK_SET); d->pos = d->end = 0; }
// Los bloqueos de archivo entre programas no hacen falta (hay uno solo) y la consola puede rechazarlos.
extern int __real_fcntl(int, int, ...);
int __wrap_fcntl(int fd, int cmd, ...) {
    va_list a; va_start(a, cmd); long x = va_arg(a, long); va_end(a);
    if (cmd == F_GETLK) { ((struct flock *)x)->l_type = F_UNLCK; return 0; }
    if (cmd == F_SETLK || cmd == F_SETLKW) return 0;
    return __real_fcntl(fd, cmd, x);
}
