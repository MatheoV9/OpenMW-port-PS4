// Llama a las funciones de gl4es que estan dentro de OpenMW y mide (BANCO2=1). Autor: MXV9
#include <elf.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
extern void LL(const char *, ...); extern uint8_t *base_inv; 
static double t(void) { struct timespec a; clock_gettime(CLOCK_MONOTONIC, &a); return a.tv_sec * 1e3 + a.tv_nsec / 1e6; }
void *simb(const char *n) { static Elf64_Sym *s; static size_t ns; static char *st; if (!s) { int f = open(getenv("ELFSIM"), O_RDONLY); struct stat x; fstat(f, &x); uint8_t *m = mmap(0, x.st_size, PROT_READ, MAP_PRIVATE, f, 0); Elf64_Ehdr *h = (void *)m; Elf64_Shdr *sh = (void *)(m + h->e_shoff); for (int i = 0; i < h->e_shnum; i++) if (sh[i].sh_type == SHT_SYMTAB) { s = (void *)(m + sh[i].sh_offset); ns = sh[i].sh_size / 24; st = (char *)m + sh[sh[i].sh_link].sh_offset; } }
    for (size_t i = 0; i < ns; i++) if (s[i].st_value && !strcmp(st + s[i].st_name, n)) return base_inv + s[i].st_value; LL("[banco] no esta %s\n", n); return 0; }
#define G(r, n, ...) r (*n)(__VA_ARGS__) = simb("gl4es_" #n)
typedef unsigned U; static int mx(int a) { return a > 0 ? a : 1; }
void banco2(void) {
    G(void, glGenTextures, int, U *); G(void, glDeleteTextures, int, U *); G(void, glBindTexture, U, U); G(void, glTexImage2D, U, int, int, int, int, int, U, U, const void *); G(void, glTexSubImage2D, U, int, int, int, int, int, U, U, const void *); G(void, glCompressedTexImage2D, U, int, U, int, int, int, int, const void *); G(void, glTexParameteri, U, U, int); G(U, glGetError, void); G(void, glCopyTexSubImage2D, U, int, int, int, int, int, int, int); G(void, glGenerateMipmap, U);
    G(void, glDrawArrays, U, int, int);
    static uint8_t px[2048 * 2048 * 4 + 64]; for (size_t i = 0; i < sizeof px; i++) px[i] = i * 7; U id[16]; double a; while (glGetError());
#define M(txt, n, ...) do { a = t(); for (int k = 0; k < n; k++) { __VA_ARGS__; } double d = (t() - a) / n; U e = glGetError(); LL("[banco2] %-52s %8.3f ms%s\n", txt, d, e ? " ERROR" : ""); while (glGetError()); } while (0)
    if (getenv("VBO")) { G(void, glGenBuffers, int, U *); G(void, glBindBuffer, U, U); G(void, glBufferData, U, long, const void *, U); G(void, glBufferSubData, U, long, long, const void *); G(void, glEnableClientState, U); G(void, glVertexPointer, int, U, int, const void *); G(void, glFinish, void); G(void, glFlush, void);
        U b[64]; glGenBuffers(64, b); static const int T[] = { 4096, 24576, 98304 };
        #define DIB glVertexPointer(3, 0x1406, 0, 0); glDrawArrays(4, 0, 300)
        glEnableClientState(0x8074);
        for (int z = 0; z < 3; z++) { char tx[90]; LL("[banco2] --- buffer de %d\n", T[z]);
            for (int i = 0; i < 64; i++) { glBindBuffer(0x8892, b[i]); glBufferData(0x8892, T[z], px, 0x88E8); DIB; } glFinish();
            snprintf(tx, 90, "BufferData %d + dibujo (x64 distintos, 10 cuadros)", T[z]); M(tx, 10, for (int i = 0; i < 64; i++) { glBindBuffer(0x8892, b[i]); glBufferData(0x8892, T[z], px, 0x88E8); DIB; } glFlush());
            snprintf(tx, 90, "BufferSubData %d + dibujo", T[z]); M(tx, 10, for (int i = 0; i < 64; i++) { glBindBuffer(0x8892, b[i]); glBufferSubData(0x8892, 0, T[z], px); DIB; } glFlush());
            snprintf(tx, 90, "BufferData(0)+SubData %d + dibujo", T[z]); M(tx, 10, for (int i = 0; i < 64; i++) { glBindBuffer(0x8892, b[i]); glBufferData(0x8892, T[z], 0, 0x88E8); glBufferSubData(0x8892, 0, T[z], px); DIB; } glFlush());
            snprintf(tx, 90, "solo dibujo"); M(tx, 10, for (int i = 0; i < 64; i++) { glBindBuffer(0x8892, b[i]); DIB; } glFlush());
        } return; }
    glGenTextures(16, id); int f = 0x1908, ub = 0x1401;
    for (int mip = 0; mip < 2; mip++) { glBindTexture(0xDE1, id[mip]); glTexParameteri(0xDE1, 0x2801, mip ? 0x2703 : 0x2601); if (mip) glTexParameteri(0xDE1, 0x8191, 1); LL("[banco2] --- video 640x480 %s\n", mip ? "con niveles (como esta)" : "sin niveles");
        M("crear", 1, glTexImage2D(0xDE1, 0, f, 640, 480, 0, f, ub, px)); M("actualizar", 5, glTexSubImage2D(0xDE1, 0, 0, 0, 640, 480, f, ub, px)); }
    static const struct { U f; int b; const char *n; } D[] = { { 0x83F1, 8, "DXT1" }, { 0x83F2, 16, "DXT3" }, { 0x83F3, 16, "DXT5" } };
    for (int d = 0; d < 3; d++) { char tx[80]; glBindTexture(0xDE1, id[4 + d]); glTexParameteri(0xDE1, 0x2801, 0x2703); snprintf(tx, 80, "%s 1024 con niveles", D[d].n); if (getenv("DXT")) M(tx, 1, for (int l = 0; l < 11; l++) { int w = 1024 >> l, b = mx((w + 3) / 4); glCompressedTexImage2D(0xDE1, l, D[d].f, w, w, 0, b * b * D[d].b, px); } glDrawArrays(4, 0, 3)); }
    glBindTexture(0xDE1, id[8]); glTexParameteri(0xDE1, 0x2801, 0x2703); glTexParameteri(0xDE1, 0x8191, 1); M("RGB 512 con niveles automaticos", 1, glTexImage2D(0xDE1, 0, 0x1907, 512, 512, 0, 0x1907, ub, px));
    glBindTexture(0xDE1, id[9]); M("RGB 512 sin niveles", 1, glTexImage2D(0xDE1, 0, 0x1907, 512, 512, 0, 0x1907, ub, px));
    glBindTexture(0xDE1, id[10]); glTexImage2D(0xDE1, 0, 0x1907, 1920, 1080, 0, 0x1907, ub, 0); M("copiar pantalla 1920x1080 (pantalla de carga)", 1, glCopyTexSubImage2D(0xDE1, 0, 0, 0, 0, 0, 1920, 1080)); glDeleteTextures(16, id);
}
