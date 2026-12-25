/* Capa de texturas entre gl4es y Piglet. Autor: MXV9
   Piglet reubica la textura entera, texel por texel y leyendo memoria de video sin cache, cada vez que se le agrega
   un nivel (y con DXT directamente se cae). Aca se juntan todos los niveles y la textura se reserva completa de una
   vez con glTexStorage2DEXT. De paso: RGB pasa a RGBA (la subida RGB va texel por texel), los niveles automaticos se
   calculan por CPU y se evitan cambios de estado repetidos. */
#include "../../SDL_internal.h"
#include "SDL_timer.h"
#ifdef __PS4__
#include <emmintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned int U;
#define Z(r, n, ...) extern r zl##n(__VA_ARGS__)
Z(void, GenTextures, int, U *); Z(void, DeleteTextures, int, const U *); Z(void, BindTexture, U, U); Z(void, ActiveTexture, U);
Z(void, TexImage2D, U, int, int, int, int, int, U, U, const void *); Z(void, TexSubImage2D, U, int, int, int, int, int, U, U, const void *);
Z(void, CompressedTexImage2D, U, int, U, int, int, int, int, const void *); Z(void, CompressedTexSubImage2D, U, int, int, int, int, int, U, int, const void *);
Z(void, TexStorage2DEXT, U, int, U, int, int); Z(void, GenerateMipmap, U); Z(void, CopyTexImage2D, U, int, U, int, int, int, int, int); Z(void, CopyTexSubImage2D, U, int, int, int, int, int, int, int);
Z(void, TexParameteri, U, U, int); Z(void, TexParameterf, U, U, float); Z(void, TexParameteriv, U, U, const int *); Z(void, TexParameterfv, U, U, const float *);
Z(void, FramebufferTexture2D, U, U, U, U, int); Z(void, BindFramebuffer, U, U); Z(void, PixelStorei, U, int); Z(U, GetError, void);
Z(void, GenBuffers, int, U *); Z(void, DeleteBuffers, int, const U *); Z(void, GenFramebuffers, int, U *); Z(U, CreateShader, U); Z(void, DeleteShader, U); Z(U, CreateProgram, void); Z(void, DeleteProgram, U); Z(void, Enable, U); Z(void, Disable, U); Z(void, CompileShader, U); Z(void, LinkProgram, U); Z(void, DeleteFramebuffers, int, const U *); Z(void, DrawArrays, U, int, int); Z(void, DrawElements, U, int, U, const void *);

enum { T2D = 0x0DE1, TCUBO = 0x8513, NMAX = 14, NU = 32 };
typedef struct { void *d; int bytes, w, h; } Nivel;
typedef struct Tex {
    U real; uint8_t vivo, cubo, inmutable, comp, pend, mip, automip; /* pend: hay datos sin mandar */
    int w, h, niveles, nesp; /* nesp: niveles especificados seguidos */ int quita; /* niveles grandes que no se mandaron */
    U inter, fmt, tipo, dxt; int par[6]; /* min, mag, s, t, aniso, otro */
    float aniso; Nivel n[NMAX]; struct { U fbo, att, tt; int niv; } adj[4]; int nadj; struct Tex *sig, *ant;
} Tex;
static Tex **s_t; static U s_nt, s_libre; static U s_unidad, s_fbo; static U s_bound[NU][2], s_realb[NU][2]; static Tex *s_pend; static int s_align = 4;
unsigned long PS4_TexBytes, PS4_TexSubidas, PS4_Dibujos, PS4_Armados, PS4_ArmadosUs; long PS4_Vivos[4]; /* mallas, texturas, destinos, shaders */ /* para el medidor */

static Tex *tex(U v) { return v && v < s_nt ? s_t[v] : NULL; }
static Tex *actual(U target) { return tex(s_bound[s_unidad][target != T2D]); }
static void lista_quitar(Tex *t) { if (!t->pend) return; t->pend = 0; if (t->ant) t->ant->sig = t->sig; else s_pend = t->sig; if (t->sig) t->sig->ant = t->ant; t->sig = t->ant = NULL; }
static void lista_poner(Tex *t) { if (t->pend) return; t->pend = 1; t->ant = NULL; t->sig = s_pend; if (s_pend) s_pend->ant = t; s_pend = t; }
static void soltar(Tex *t) { int i; for (i = 0; i < NMAX; i++) { free(t->n[i].d); t->n[i].d = NULL; t->n[i].bytes = 0; } }
static void unidad(U u) { if (u != s_unidad) { s_unidad = u; zlActiveTexture(0x84C0 + u); } }
static void ligar_real(U u, int c, U real) { if (s_realb[u][c] != real) { U v = s_unidad; unidad(u); zlBindTexture(c ? TCUBO : T2D, real); s_realb[u][c] = real; unidad(v); } }
static int bpp(U f, U t) { if (t == 0x8363 || t == 0x8033 || t == 0x8034) return 2; if (t != 0x1401) return 0; switch (f) { case 0x1908: case 0x80E1: return 4; case 0x1907: return 3; case 0x190A: case 0x8227: return 2; case 0x1906: case 0x1909: case 0x1903: return 1; } return 0; }
static U con_tamano(U f, U t) { if (t == 0x8363) return 0x8D62; if (t == 0x8033) return 0x8056; if (t == 0x8034) return 0x8057; if (t != 0x1401) return 0; switch (f) { case 0x1908: case 0x1907: return 0x8058; case 0x80E1: return 0x93A1; case 0x1909: return 0x8040; case 0x190A: return 0x8045; case 0x1906: return 0x803C; case 0x1903: return 0x8229; case 0x8227: return 0x822B; } return 0; }
static int max_niveles(const Tex *t) { int m = t->w < t->h ? t->w : t->h, n = 1; while ((m >>= 1) >= (t->comp ? 4 : 1)) n++; return n < NMAX ? n : NMAX; }
static int sin_mip(int f) { return f == 0x2700 || f == 0x2702 ? 0x2600 : f == 0x2701 || f == 0x2703 ? 0x2601 : f; }
static void filtro(Tex *t) { const int f = t->mip ? t->par[0] : sin_mip(t->par[0]); zlTexParameteri(t->cubo ? TCUBO : T2D, 0x2801, f); }
static void params(Tex *t) { const U g = t->cubo ? TCUBO : T2D; filtro(t); zlTexParameteri(g, 0x2800, t->par[1]); zlTexParameteri(g, 0x2802, t->par[2]); zlTexParameteri(g, 0x2803, t->par[3]); if (t->aniso > 1) zlTexParameterf(g, 0x84FE, t->aniso); }
/* La textura cambia de nombre real: se vuelve a poner donde estaba. */
static void renovar(Tex *t) {
    const int c = t->cubo; U viejo = t->real, u, i; zlGenTextures(1, &t->real);
    for (u = 0; u < NU; u++) if (viejo && s_realb[u][c] == viejo) s_realb[u][c] = 0;
    ligar_real(s_unidad, c, t->real); params(t);
    for (u = 0; u < NU; u++) if (u != s_unidad && s_t[s_bound[u][c]] == t) ligar_real(u, c, t->real);
    if (viejo) { for (i = 0; i < (U)t->nadj; i++) { zlBindFramebuffer(0x8D40, t->adj[i].fbo); zlFramebufferTexture2D(0x8D40, t->adj[i].att, t->adj[i].tt, t->real, t->adj[i].niv); } if (t->nadj) zlBindFramebuffer(0x8D40, s_fbo); zlDeleteTextures(1, &viejo); }
}
static void *rgb_a_rgba(const uint8_t *s, int w, int h, int paso) { uint32_t *d = malloc((size_t)w * h * 4), *q = d; int x, y; if (!d) return NULL; for (y = 0; y < h; y++, s += paso) { const uint8_t *p = s; for (x = 0; x < w - 1; x++, p += 3) { uint32_t v; memcpy(&v, p, 4); *q++ = v | 0xFF000000u; } *q++ = p[0] | p[1] << 8 | p[2] << 16 | 0xFF000000u; } return d; }
static void *copia(const uint8_t *s, int w, int h, int b, int paso) { const size_t f = (size_t)w * b; uint8_t *d = malloc(f * h); int y; if (!d) return NULL; if ((size_t)paso == f) memcpy(d, s, f * h); else for (y = 0; y < h; y++) memcpy(d + f * y, s + (size_t)paso * y, f); return d; }
static int paso_de(int w, int b) { const int f = w * b; return (f + s_align - 1) / s_align * s_align; }
/* Mitad de tamano promediando de a 4 (8 bits por canal). */
static void *mitad(const uint8_t *s, int w, int h, int b, int *nw, int *nh) {
    const int W = w > 1 ? w / 2 : 1, H = h > 1 ? h / 2 : 1, dx = w > 1 ? b : 0; uint8_t *d = malloc((size_t)W * H * b), *q = d; int x, y, c; if (!d) return NULL;
    for (y = 0; y < H; y++) { const uint8_t *a = s + (size_t)w * b * (h > 1 ? y * 2 : 0), *e = h > 1 ? a + (size_t)w * b : a; x = 0;
        if (b == 4 && w > 1) { const __m128i u = _mm_set1_epi16(2), z = _mm_setzero_si128(); for (; x + 4 <= W; x += 4, a += 32, e += 32, q += 16) { const __m128i p0 = _mm_loadu_si128((const __m128i *)a), p1 = _mm_loadu_si128((const __m128i *)(a + 16)), r0 = _mm_loadu_si128((const __m128i *)e), r1 = _mm_loadu_si128((const __m128i *)(e + 16));
                const __m128i s0 = _mm_add_epi16(_mm_unpacklo_epi8(p0, z), _mm_unpacklo_epi8(r0, z)), s1 = _mm_add_epi16(_mm_unpackhi_epi8(p0, z), _mm_unpackhi_epi8(r0, z)), s2 = _mm_add_epi16(_mm_unpacklo_epi8(p1, z), _mm_unpacklo_epi8(r1, z)), s3 = _mm_add_epi16(_mm_unpackhi_epi8(p1, z), _mm_unpackhi_epi8(r1, z));
                const __m128i t0 = _mm_add_epi16(_mm_unpacklo_epi64(s0, s1), _mm_unpackhi_epi64(s0, s1)), t1 = _mm_add_epi16(_mm_unpacklo_epi64(s2, s3), _mm_unpackhi_epi64(s2, s3)); _mm_storeu_si128((__m128i *)q, _mm_packus_epi16(_mm_srli_epi16(_mm_add_epi16(t0, u), 2), _mm_srli_epi16(_mm_add_epi16(t1, u), 2))); } }
        for (; x < W; x++, a += 2 * b, e += 2 * b) for (c = 0; c < b; c++) *q++ = (uint8_t)((a[c] + a[c + dx] + e[c] + e[c + dx] + 2) >> 2); }
    *nw = W; *nh = H; return d;
}
static void dxt_bloque(const uint8_t *s, U f, uint8_t o[16][4]) { /* descomprime un bloque de 4x4 */
    const uint8_t *c = f >= 0x83F2 ? s + 8 : s; const int c0 = c[0] | c[1] << 8, c1 = c[2] | c[3] << 8; int p[4][4], i, k; uint32_t ix; memcpy(&ix, c + 4, 4);
#define E5(v) (((v) << 3) | ((v) >> 2))
#define E6(v) (((v) << 2) | ((v) >> 4))
    p[0][0] = E5(c0 >> 11); p[0][1] = E6((c0 >> 5) & 63); p[0][2] = E5(c0 & 31); p[1][0] = E5(c1 >> 11); p[1][1] = E6((c1 >> 5) & 63); p[1][2] = E5(c1 & 31); p[0][3] = p[1][3] = p[2][3] = p[3][3] = 255;
    for (k = 0; k < 3; k++) { if (c0 > c1 || f >= 0x83F2) { p[2][k] = (2 * p[0][k] + p[1][k]) / 3; p[3][k] = (p[0][k] + 2 * p[1][k]) / 3; } else { p[2][k] = (p[0][k] + p[1][k]) / 2; p[3][k] = 0; } }
    if (c0 <= c1 && f == 0x83F1) p[3][3] = 0;
    for (i = 0; i < 16; i++) for (k = 0; k < 4; k++) o[i][k] = (uint8_t)p[(ix >> (2 * i)) & 3][k];
    if (f == 0x83F2) for (i = 0; i < 16; i++) o[i][3] = (uint8_t)(((s[i / 2] >> (4 * (i & 1))) & 15) * 17);
    if (f == 0x83F3) { const int a0 = s[0], a1 = s[1]; int a[8]; uint64_t q = 0; memcpy(&q, s + 2, 6); a[0] = a0; a[1] = a1; for (i = 1; i < 7; i++) a[i + 1] = a0 > a1 ? ((7 - i) * a0 + i * a1) / 7 : i < 5 ? ((5 - i) * a0 + i * a1) / 5 : i == 5 ? 0 : 255; for (i = 0; i < 16; i++) o[i][3] = (uint8_t)a[(q >> (3 * i)) & 7]; }
}
static void *dxt_a_rgba(const uint8_t *s, U f, int w, int h) { uint8_t *d = malloc((size_t)w * h * 4), o[16][4]; const int b = f >= 0x83F2 ? 16 : 8; int x, y, i; if (!d) return NULL; for (y = 0; y < h; y += 4) for (x = 0; x < w; x += 4, s += b) { dxt_bloque(s, f, o); for (i = 0; i < 16; i++) if (x + (i & 3) < w && y + i / 4 < h) memcpy(d + ((size_t)(y + i / 4) * w + x + (i & 3)) * 4, o[i], 4); } return d; }
/* Las texturas de 4096 de algunos mods llenan la memoria de video sin que se note en 1080p: se saltean los niveles mas
   grandes que el limite del lanzador, y mas todavia si no hay lugar. Devuelve cuantos niveles quedan. */
static int s_corto; /* veces que falto memoria: desde ahi las texturas nuevas van mas chicas, para que alcance para el resto */
static int tex_max(void) { static int v; int c; if (!v) { const char *e = getenv("PS4_TEXMAX"); v = e ? atoi(e) : 0; if (v < 256) v = 2048; if (v > 4096) v = 4096; } c = s_corto > 8 ? 256 : s_corto > 3 ? 512 : s_corto ? 1024 : v; return c < v ? c : v; }
static int saltear(Tex *t, int n, int k) { int i; if (k > n - 1) k = n - 1; if (k < 1) return n; for (i = 0; i < k; i++) free(t->n[i].d); memmove(t->n, t->n + k, (size_t)(NMAX - k) * sizeof t->n[0]); memset(t->n + NMAX - k, 0, (size_t)k * sizeof t->n[0]); t->quita += k; return n - k; }
static int sobran(const Tex *t, int n) { int k = 0; const int tope = tex_max(); while (k < n - 4 && (t->n[k].w > tope || t->n[k].h > tope)) k++; while (k && t->comp && ((t->n[k].w | t->n[k].h) & 3)) k--; return k; }
/* Manda a Piglet lo que estaba juntado. Deja la textura ligada en la unidad activa como estaba. */
static void materializar(Tex *t) {
    const U g = t->cubo ? TCUBO : T2D; const U antes = s_realb[s_unidad][t->cubo]; int n = 0, m, i, fuera = 0; Tex *lig = actual(g);
    if (!t->pend) return; lista_quitar(t);
    if (t->comp && ((t->w & 3) || (t->h & 3))) { /* tamano que Piglet no acepta comprimido */
        for (i = 0; i < NMAX && t->n[i].d; i++) { void *d = dxt_a_rgba(t->n[i].d, t->dxt, t->n[i].w, t->n[i].h); free(t->n[i].d); t->n[i].d = d; t->n[i].bytes = t->n[i].w * t->n[i].h * 4; } t->comp = 0; t->fmt = 0x1908; t->tipo = 0x1401; t->inter = 0x8058; fuera = 1; }
    while (n < NMAX && t->n[n].d) n++;
    m = max_niveles(t);
    if (n == 1 && t->automip && !t->comp && m > 1 && bpp(t->fmt, t->tipo) && t->tipo == 0x1401) { const int b = bpp(t->fmt, t->tipo); while (n < m) { t->n[n].d = mitad(t->n[n - 1].d, t->n[n - 1].w, t->n[n - 1].h, b, &t->n[n].w, &t->n[n].h); if (!t->n[n].d) break; n++; } }
    if (n > m) n = m;
    if (n > 1 && !t->comp && !con_tamano(t->fmt, t->tipo)) n = 1;
    if (n < 1) { soltar(t); return; }
    { const int q = t->quita, k = n > 1 ? sobran(t, n) : 0; t->quita = 0; if (k) n = saltear(t, n, k); if (q != t->quita) t->nesp = 0; }
    ligar_real(s_unidad, t->cubo, t->real);
    if (s_align != 1) zlPixelStorei(0x0CF5, 1);
    if (n > 1) {
        const int mismo = t->inmutable && t->niveles == n && !fuera && t->nesp == -1;
        if (!mismo) { t->mip = 1; renovar(t); while (zlGetError()) { } zlTexStorage2DEXT(g, n, t->comp ? t->dxt : con_tamano(t->fmt, t->tipo), t->n[0].w, t->n[0].h);
            for (i = zlGetError(); i && n > 4 && t->n[0].w > 64 && !(t->comp && ((t->n[1].w | t->n[1].h) & 3)); i = zlGetError()) { s_corto++; if (s_corto < 9) printf("[PS4] textura de %dx%d: sin memoria de video, va a la mitad\n", t->n[0].w, t->n[0].h); n = saltear(t, n, 1); renovar(t); while (zlGetError()) { } zlTexStorage2DEXT(g, n, t->comp ? t->dxt : con_tamano(t->fmt, t->tipo), t->n[0].w, t->n[0].h); }
            if (i) { static int avisos; s_corto++; if (avisos++ < 5) printf("[PS4] textura de %dx%d con %d niveles: sin memoria de video\n", t->w, t->h, n); t->inmutable = 0; t->niveles = 0; t->mip = 0; if (s_align != 1) zlPixelStorei(0x0CF5, s_align); soltar(t); t->nesp = 0; if (lig != t) ligar_real(s_unidad, t->cubo, lig ? lig->real : 0); return; } }
        for (i = 0; i < n; i++) if (t->comp) zlCompressedTexSubImage2D(g, i, 0, 0, t->n[i].w, t->n[i].h, t->dxt, t->n[i].bytes, t->n[i].d); else zlTexSubImage2D(g, i, 0, 0, t->n[i].w, t->n[i].h, t->fmt == 0x1907 ? 0x1908 : t->fmt, t->tipo, t->n[i].d);
        t->inmutable = 1; t->niveles = n; t->mip = 1; filtro(t);
    } else {
        t->mip = 0; if (t->inmutable) { t->inmutable = 0; renovar(t); }
        if (t->comp) zlCompressedTexImage2D(g, 0, t->dxt, t->w, t->h, 0, t->n[0].bytes, t->n[0].d); else zlTexImage2D(g, 0, t->fmt == 0x1907 ? 0x1908 : t->fmt, t->w, t->h, 0, t->fmt == 0x1907 ? 0x1908 : t->fmt, t->tipo, t->n[0].d);
        t->niveles = 1; filtro(t);
    }
    if (t->fmt == 0x1907) t->fmt = 0x1908;
    if (s_align != 1) zlPixelStorei(0x0CF5, s_align);
    for (i = 0; i < n; i++) { PS4_TexBytes += t->n[i].bytes ? t->n[i].bytes : t->n[i].w * t->n[i].h * 4; } PS4_TexSubidas++;
    t->nesp = 0; soltar(t); if (lig != t) ligar_real(s_unidad, t->cubo, lig ? lig->real : antes == t->real ? 0 : antes);
}
static void descargar(void) { while (s_pend) materializar(s_pend); }

static void f_GenTextures(int n, U *r) { int i; for (i = 0; i < n; i++) { U v = s_libre; Tex *t = calloc(1, sizeof *t); PS4_Vivos[1]++; if (!s_nt) { s_nt = 1024; s_t = calloc(s_nt, sizeof *s_t); s_libre = v = 1; } while (v < s_nt && s_t[v]) v++; if (v == s_nt) { Tex **g = realloc(s_t, 2 * s_nt * sizeof *s_t); if (!g) { free(t); r[i] = 0; continue; } s_t = g; memset(s_t + s_nt, 0, s_nt * sizeof *s_t); s_nt *= 2; } t->vivo = 1; t->par[0] = 0x2702; t->par[1] = 0x2601; t->par[2] = t->par[3] = 0x2901; s_t[v] = t; s_libre = v + 1; r[i] = v; } }
static void f_DeleteTextures(int n, const U *r) { int i; U u, c; for (i = 0; i < n; i++) { Tex *t = tex(r[i]); if (!t) continue; PS4_Vivos[1]--; lista_quitar(t); soltar(t); for (u = 0; u < NU; u++) for (c = 0; c < 2; c++) { if (s_bound[u][c] == r[i]) s_bound[u][c] = 0; if (t->real && s_realb[u][c] == t->real) s_realb[u][c] = 0; } if (t->real) zlDeleteTextures(1, &t->real); free(t); s_t[r[i]] = NULL; if (r[i] < s_libre) s_libre = r[i]; } }
static int f_IsTexture(U v) { return tex(v) != NULL; }
static void f_ActiveTexture(U u) { u -= 0x84C0; if (u < NU) unidad(u); }
static void f_BindTexture(U g, U v) { const int c = g != T2D; Tex *t = tex(v); s_bound[s_unidad][c] = v; if (!t) { ligar_real(s_unidad, c, 0); return; } if (!t->real) { t->cubo = (uint8_t)c; zlGenTextures(1, &t->real); ligar_real(s_unidad, c, t->real); params(t); } else ligar_real(s_unidad, c, t->real); }
static void base(Tex *t, int w, int h, U inter, U f, U tp, U dxt) { const int igual = t->w == w && t->h == h && t->fmt == f && t->tipo == tp && t->dxt == dxt; soltar(t); t->nesp = igual && t->inmutable ? -1 : 0; t->w = w; t->h = h; t->inter = inter; t->fmt = f; t->tipo = tp; t->dxt = dxt; t->comp = dxt != 0; }
static void f_TexImage2D(U g, int l, int inter, int w, int h, int b, U f, U tp, const void *p) {
    Tex *t = actual(g); const int k = bpp(f, tp);
    if (!t || g != T2D) { if (l == 0) { void *q = f == 0x1907 && k == 3 && p ? rgb_a_rgba(p, w, h, paso_de(w, 3)) : NULL; if (t) t->mip = 0; zlTexImage2D(g, 0, q ? 0x1908 : inter, w, h, b, q ? 0x1908 : f, tp, q ? q : p); free(q); if (t) filtro(t); } return; }
    if (l >= NMAX || w < 1 || h < 1) return;
    if (l == 0) {
        lista_quitar(t); 
        if (!p && f == 0x1907 && tp == 0x1401) inter = f = 0x1908; /* Piglet no puede dibujar en RGB */
        if (!p || !k) { soltar(t); t->w = w; t->h = h; t->inter = inter; t->fmt = f; t->tipo = tp; t->dxt = 0; t->comp = 0; t->nesp = 0; t->quita = 0; t->niveles = 1; t->mip = 0; if (t->inmutable) { t->inmutable = 0; renovar(t); } zlTexImage2D(g, 0, inter, w, h, b, f, tp, p); filtro(t); return; }
        base(t, w, h, inter, f, tp, 0);
    } else if (!p || !t->pend || !k || f != (t->fmt) || t->comp) { if (p && k && t->inmutable && l < t->niveles && !t->pend && f == t->fmt) zlTexSubImage2D(g, l, 0, 0, w, h, f, tp, p); return; }
    free(t->n[l].d); t->n[l].d = f == 0x1907 && k == 3 ? rgb_a_rgba(p, w, h, paso_de(w, 3)) : copia(p, w, h, k, paso_de(w, k)); t->n[l].w = w; t->n[l].h = h; t->n[l].bytes = w * h * (k == 3 ? 4 : k); lista_poner(t);
}
static void f_CompressedTexImage2D(U g, int l, U inter, int w, int h, int b, int n, const void *p) {
    Tex *t = actual(g); if (!t || g != T2D) { if (l == 0) { if (t) t->mip = 0; zlCompressedTexImage2D(g, 0, inter, w, h, b, n, p); if (t) filtro(t); } return; } if (l >= NMAX || !p) return;
    if (w < 1 || h < 1 || n < ((w + 3) / 4) * ((h + 3) / 4) * (inter >= 0x83F2 && inter <= 0x83F3 ? 16 : 8)) return; /* archivo cortado */
    if (l == 0) { lista_quitar(t); base(t, w, h, inter, inter, 0, inter); } else if (!t->pend || t->dxt != inter) return;
    free(t->n[l].d); t->n[l].d = malloc((size_t)n + 16); if (t->n[l].d) memcpy(t->n[l].d, p, (size_t)n); t->n[l].bytes = n; t->n[l].w = w; t->n[l].h = h; lista_poner(t);
}
static void f_TexSubImage2D(U g, int l, int x, int y, int w, int h, U f, U tp, const void *p) {
    Tex *t = actual(g); void *q = NULL; int al = s_align; if (!p || w < 1 || h < 1) return;
    if (t && g == T2D) { if (t->pend) { const int k = bpp(f, tp); if (!x && !y && l < NMAX && t->n[l].d && t->n[l].w == w && t->n[l].h == h && f == t->fmt && tp == t->tipo && k) { free(t->n[l].d); t->n[l].d = k == 3 ? rgb_a_rgba(p, w, h, paso_de(w, 3)) : copia(p, w, h, k, paso_de(w, k)); return; } materializar(t); }
        if (t->quita) { if (l < t->quita) return; l -= t->quita; }
        if (l >= (t->niveles ? t->niveles : 1)) return;
        if (f == 0x1907 && tp == 0x1401 && t->fmt == 0x1907 && !t->nadj && !t->comp) { zlTexImage2D(g, 0, 0x1908, t->w, t->h, 0, 0x1908, 0x1401, NULL); t->fmt = 0x1908; }
        if (f == 0x1907 && tp == 0x1401 && t->fmt == 0x1908) { q = rgb_a_rgba(p, w, h, paso_de(w, 3)); f = 0x1908; } }
    if (q && al != 1) zlPixelStorei(0x0CF5, 4);
    zlTexSubImage2D(g, l, x, y, w, h, f, tp, q ? q : p);
    if (q && al != 1) zlPixelStorei(0x0CF5, al);
    free(q); PS4_TexBytes += (unsigned long)w * h * 4; PS4_TexSubidas++;
}
static void f_CompressedTexSubImage2D(U g, int l, int x, int y, int w, int h, U f, int n, const void *p) { Tex *t = actual(g); if (t && t->pend) materializar(t); if (t && t->quita) { if (l < t->quita) return; l -= t->quita; } if (t && g == T2D && l >= (t->niveles ? t->niveles : 1)) return; zlCompressedTexSubImage2D(g, l, x, y, w, h, f, n, p); }
static void f_GenerateMipmap(U g) {
    Tex *t = actual(g); int n; if (!t || g != T2D) return;
    if (t->pend) { for (n = 1; n < NMAX; n++) { free(t->n[n].d); t->n[n].d = NULL; } t->automip = 1; if (t->nesp == -1 && t->niveles < 2) t->nesp = 0; materializar(t); return; }
    if (t->comp || (t->w & (t->w - 1)) || (t->h & (t->h - 1)) || t->w != t->h) return; /* copia lenta: mejor sin niveles */
    zlGenerateMipmap(g); if (!t->mip) { t->mip = 1; filtro(t); }
}
static void f_CopyTexImage2D(U g, int l, U inter, int x, int y, int w, int h, int b) { Tex *t = actual(g); if (t && t->pend) { lista_quitar(t); soltar(t); } if (l) return; if (t && g == T2D) { t->w = w; t->h = h; t->fmt = inter; t->tipo = 0x1401; t->comp = 0; t->dxt = 0; t->quita = 0; t->niveles = 1; t->mip = 0; if (t->inmutable) { t->inmutable = 0; renovar(t); } } zlCopyTexImage2D(g, l, inter, x, y, w, h, b); if (t) filtro(t); }
static void f_CopyTexSubImage2D(U g, int l, int dx, int dy, int x, int y, int w, int h) { Tex *t = actual(g); if (t && t->pend) materializar(t); if (!l) zlCopyTexSubImage2D(g, l, dx, dy, x, y, w, h); }
static void f_TexParameteri(U g, U p, int v) { Tex *t = actual(g); if (t) { const int k = p == 0x2801 ? 0 : p == 0x2800 ? 1 : p == 0x2802 ? 2 : p == 0x2803 ? 3 : -1; if (k >= 0) { if (t->par[k] == v) return; t->par[k] = v; if (k == 0) { filtro(t); return; } } if (p == 0x84FE) { if (t->aniso == (float)v) return; t->aniso = (float)v; } if (p == 0x8191 || p == 0x813C || p == 0x813D) return; } zlTexParameteri(g, p, v); }
static void f_TexParameterf(U g, U p, float v) { if (p == 0x84FE) { Tex *t = actual(g); if (t) { if (t->aniso == v) return; t->aniso = v; } zlTexParameterf(g, p, v); } else f_TexParameteri(g, p, (int)v); }
static void f_TexParameteriv(U g, U p, const int *v) { if (p == 0x1004) return; f_TexParameteri(g, p, v[0]); }
static void f_TexParameterfv(U g, U p, const float *v) { if (p == 0x1004) return; f_TexParameterf(g, p, v[0]); }
static void f_BindFramebuffer(U g, U f) { if (g == 0x8D40 && f == s_fbo) return; if (g == 0x8D40) s_fbo = f; zlBindFramebuffer(g, f); }
static void f_DeleteFramebuffers(int n, const U *r) { int i, k; U v; for (i = 0; i < n; i++) { if (!r[i]) continue; if (r[i] == s_fbo) s_fbo = 0; for (v = 1; v < s_nt; v++) if (s_t[v]) for (k = 0; k < s_t[v]->nadj; k++) if (s_t[v]->adj[k].fbo == r[i]) s_t[v]->adj[k--] = s_t[v]->adj[--s_t[v]->nadj]; } zlDeleteFramebuffers(n, r); PS4_Vivos[2] -= n; }
static void f_FramebufferTexture2D(U g, U att, U tt, U v, int l) { Tex *t = tex(v); int i; if (t) { if (t->pend) materializar(t); for (i = 0; i < t->nadj; i++) if (t->adj[i].fbo == s_fbo && t->adj[i].att == att) break; if (i < 4) { t->adj[i].fbo = s_fbo; t->adj[i].att = att; t->adj[i].tt = tt; t->adj[i].niv = l; if (i == t->nadj) t->nadj++; } } zlFramebufferTexture2D(g, att, tt, t ? t->real : 0, l); }
static void f_PixelStorei(U p, int v) { if (p == 0x0CF5) { if (v == s_align) return; s_align = v; } zlPixelStorei(p, v); }
static void f_DrawArrays(U m, int a, int n) { if (s_pend) descargar(); PS4_Dibujos++; zlDrawArrays(m, a, n); }
static void f_DrawElements(U m, int n, U t, const void *p) { if (s_pend) descargar(); PS4_Dibujos++; zlDrawElements(m, n, t, p); }
/* compilar y enlazar shaders: se cuenta cuanto se tarda, es la causa mas comun de tirones */
static void f_CompileShader(U s) { Uint64 a = SDL_GetPerformanceCounter(); zlCompileShader(s); PS4_ArmadosUs += (unsigned long)((SDL_GetPerformanceCounter() - a) * 1000000 / SDL_GetPerformanceFrequency()); }
static void f_LinkProgram(U p) { Uint64 a = SDL_GetPerformanceCounter(); zlLinkProgram(p); PS4_Armados++; PS4_ArmadosUs += (unsigned long)((SDL_GetPerformanceCounter() - a) * 1000000 / SDL_GetPerformanceFrequency()); }
/* gl4es deja pasar modos que GLES2 no tiene: Piglet los rechaza y escribe un error en el registro cada vez. */
static int existe(U c) { switch (c) { case 0x0B44: case 0x0B71: case 0x0B90: case 0x0BD0: case 0x0BE2: case 0x0C11: case 0x8037: case 0x809E: case 0x80A0: return 1; } { static U v[8]; static int n; int i; for (i = 0; i < n && v[i] != c; i++) { } if (i == n && n < 8) { v[n++] = c; printf("[PS4] modo 0x%04x no existe en la consola\n", c); } } return 0; }
/* Piglet tiene lugar para 20480 objetos en total. Se deja margen para texturas y shaders: las mallas que sobran se dibujan desde la RAM. */
int PS4_LugarMallas(void) { static int avisos; if (PS4_Vivos[0] + PS4_Vivos[1] < 17500) return 1; if (avisos++ < 3) printf("[PS4] demasiadas mallas: %ld\n", PS4_Vivos[0]); return 0; }
static void f_GenBuffers(int n, U *r) { int i; for (i = 0; i < n; i++) { r[i] = 0; zlGenBuffers(1, r + i); if (r[i]) PS4_Vivos[0]++; } }
static void f_DeleteBuffers(int n, const U *r) { int i; for (i = 0; i < n; i++) if (r[i]) { zlDeleteBuffers(1, r + i); PS4_Vivos[0]--; } }
static void f_GenFramebuffers(int n, U *r) { zlGenFramebuffers(n, r); PS4_Vivos[2] += n; }
static U f_CreateShader(U t) { PS4_Vivos[3]++; return zlCreateShader(t); }
static void f_DeleteShader(U s) { if (s) PS4_Vivos[3]--; zlDeleteShader(s); }
static U f_CreateProgram(void) { PS4_Vivos[3]++; return zlCreateProgram(); }
static void f_DeleteProgram(U p) { if (p) PS4_Vivos[3]--; zlDeleteProgram(p); }
static void f_Enable(U c) { if (existe(c)) zlEnable(c); }
static void f_Disable(U c) { if (existe(c)) zlDisable(c); }
#define F(n) { "gl" #n, (void (*)(void))f_##n },
void *PS4_FuncionTex(const char *nombre)
{
    static const struct { const char *n; void (*f)(void); } T[] = { F(GenTextures) F(DeleteTextures) F(IsTexture) F(ActiveTexture) F(BindTexture) F(TexImage2D) F(TexSubImage2D) F(CompressedTexImage2D) F(CompressedTexSubImage2D) F(GenerateMipmap) F(CopyTexImage2D) F(CopyTexSubImage2D) F(TexParameteri) F(TexParameterf) F(TexParameteriv) F(TexParameterfv) F(BindFramebuffer) F(DeleteFramebuffers) F(FramebufferTexture2D) F(PixelStorei) F(DrawArrays) F(DrawElements) F(CompileShader) F(LinkProgram) F(Enable) F(Disable) F(GenBuffers) F(DeleteBuffers) F(GenFramebuffers) F(CreateShader) F(DeleteShader) F(CreateProgram) F(DeleteProgram) };
    unsigned i; for (i = 0; i < SDL_arraysize(T); i++) if (strcmp(T[i].n, nombre) == 0) return (void *)T[i].f; return NULL;
}
#endif
