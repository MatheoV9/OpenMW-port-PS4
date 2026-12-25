// Mide funciones del Piglet real (BANCO=1). Autor: MXV9
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
extern void *real_exp(const char *); extern void LL(const char *, ...);
static double t(void) { struct timespec a; clock_gettime(CLOCK_MONOTONIC, &a); return a.tv_sec * 1e3 + a.tv_nsec / 1e6; }
#define G(r, n, ...) r (*n)(__VA_ARGS__) = real_exp(#n)
typedef unsigned U; static int mx(int a) { return a > 0 ? a : 1; }
void banco(void) {
    if (getenv("PALABRAS")) { static const char *P[] = { "sample","linear","centroid","point","line","triangle","texture","sampler","matrix","vector","string","register","packoffset","unsigned","half","double","min16float","interface","cbuffer","tbuffer","groupshared","precise","shared","nointerpolation","noperspective","row_major","column_major","snorm","unorm","uint","dword","pass","technique","compile","stateblock","asm","static","inline","extern","volatile","typedef","namespace","export","auto","catch","char","class","delete","new","this","template","operator","private","protected","public","try","throw","using","virtual","friend","goto","switch","case","default","short","long","signed","sizeof","union","enum","buffer","half3","half4","float2","float3","float4","float4x4","half2","int2","bool2","uint2","mul","lerp","frac","saturate","ddx","ddy","tex2D","atan2","fmod","rsqrt","rcp","clip","isnan","isinf","isfinite","sincos","ldexp","log10","round","trunc","any","all","lit","dst","noise","input","output","position","color","normal","depth","mad","determinant","transpose","SV_Position","Texture2D","SamplerState","RWBuffer","cross","reflect","length","distance","mix","fract","mod","smoothstep","step","sign","floor","ceil","degrees","radians","offset","scale","res","temp","tmp","result","value","coord","uv","tex","amount","strength","weight","sum","main_","inst","instance","index","time","near","far","NEAR","FAR","screen","ray","reflection","refraction","shadow","light","exp2","exp10","mad24","interp","flat","smooth","patch","subroutine","common","partition","active","filter","image1D","superp","external","fixed","hvec2","input_","packed","sampler1D","sampler3D" };
        unsigned (*cs)(unsigned) = real_exp("glCreateShader"); void (*ss)(unsigned, int, const char **, const int *) = real_exp("glShaderSource"); void (*co)(unsigned) = real_exp("glCompileShader"); void (*gi)(unsigned, unsigned, int *) = real_exp("glGetShaderiv"); void (*ds)(unsigned) = real_exp("glDeleteShader");
        for (unsigned i = 0; i < sizeof P / sizeof *P; i++) { char b[400]; const char *q = b; snprintf(b, 400, "#version 100\nprecision highp float;\nuniform vec3 a;\nvoid main() { vec3 %s = a; gl_FragColor = vec4(%s * 2.0, 1.0); }\n", P[i], P[i]); unsigned s = cs(0x8B30); int ok = 0; ss(s, 1, &q, 0); co(s); gi(s, 0x8B81, &ok); if (!ok) LL("[palabra] %s\n", P[i]); ds(s); } return; }

    G(void, glGenTextures, int, U *); G(void, glDeleteTextures, int, U *); G(void, glBindTexture, U, U); G(void, glTexImage2D, U, int, int, int, int, int, U, U, const void *); G(void, glTexSubImage2D, U, int, int, int, int, int, U, U, const void *);
    G(void, glCompressedTexImage2D, U, int, U, int, int, int, int, const void *); G(void, glCompressedTexSubImage2D, U, int, int, int, int, int, U, int, const void *); G(void, glTexStorage2DEXT, U, int, U, int, int); G(void, glGenerateMipmap, U); G(void, glCopyTexSubImage2D, U, int, int, int, int, int, int, int); G(void, glCopyTexImage2D, U, int, U, int, int, int, int, int); G(U, glGetError, void); G(void, glTexParameteri, U, U, int); G(void, glFinish, void); G(void, glReadPixels, int, int, int, int, U, U, void *);
    static uint8_t px[4096 * 1024 * 4 + 64]; for (size_t i = 0; i < sizeof px; i++) px[i] = i * 7; U id[64]; double a; while (glGetError());
#define M(txt, n, ...) do { a = t(); for (int k = 0; k < n; k++) { __VA_ARGS__; } double d = (t() - a) / n; U e = glGetError(); LL("[banco] %-58s %8.3f ms%s\n", txt, d, e ? " ERROR" : ""); while (glGetError()); } while (0)
    glGenTextures(64, id); int f = 0x1908, ub = 0x1401;
    glBindTexture(0xDE1, id[0]); M("glTexImage2D 640x480 RGBA, un nivel", 5, glTexImage2D(0xDE1, 0, f, 640, 480, 0, f, ub, px));
    M("glTexSubImage2D 640x480 RGBA (un nivel)", 10, glTexSubImage2D(0xDE1, 0, 0, 0, 640, 480, f, ub, px));
    glBindTexture(0xDE1, id[1]); M("glTexImage2D 640x480 con 10 niveles", 1, for (int l = 0; l < 10; l++) glTexImage2D(0xDE1, l, f, mx(640 >> l), mx(480 >> l), 0, f, ub, px));
    M("  y despues actualizar los 10 niveles", 5, for (int l = 0; l < 10; l++) glTexSubImage2D(0xDE1, l, 0, 0, mx(640 >> l), mx(480 >> l), f, ub, px));
    M("  actualizar solo el nivel 0", 5, glTexSubImage2D(0xDE1, 0, 0, 0, 640, 480, f, ub, px));
    M("  glGenerateMipmap", 5, glGenerateMipmap(0xDE1));
    glBindTexture(0xDE1, id[2]); glTexImage2D(0xDE1, 0, f, 1024, 1024, 0, f, ub, px); M("glGenerateMipmap 1024x1024 (primera)", 1, glGenerateMipmap(0xDE1));
    glBindTexture(0xDE1, id[3]); M("glTexImage2D 1024x1024 RGBA un nivel", 1, glTexImage2D(0xDE1, 0, f, 1024, 1024, 0, f, ub, px));
    glBindTexture(0xDE1, id[4]); M("glTexImage2D 1024x1024 RGBA 11 niveles", 1, for (int l = 0; l < 11; l++) glTexImage2D(0xDE1, l, f, 1024 >> l, 1024 >> l, 0, f, ub, px));
    static const struct { int f, b; const char *n; } D[] = { { 0x83F1, 8, "DXT1" }, { 0x83F2, 16, "DXT3" }, { 0x83F3, 16, "DXT5" } };
    for (int d = 0; d < 3; d++) for (int s = 256; s <= 1024; s *= 4) { char tx[99]; int nl = s == 256 ? 9 : 11; 
        if (getenv("NIVELES")) { glBindTexture(0xDE1, id[5 + d * 6 + (s > 256) * 3]); snprintf(tx, 99, "%s %d nivel por nivel (%d)", D[d].n, s, nl); M(tx, 1, for (int l = 0; l < nl; l++) { int w = s >> l, b = mx((w + 3) / 4); glCompressedTexImage2D(0xDE1, l, D[d].f, w, w, 0, b * b * D[d].b, px); }); }
        glBindTexture(0xDE1, id[6 + d * 6 + (s > 256) * 3]); snprintf(tx, 99, "%s %d reservada entera (TexStorage)", D[d].n, s); M(tx, 1, glTexStorage2DEXT(0xDE1, nl, D[d].f, s, s); for (int l = 0; l < nl; l++) { int w = s >> l, b = mx((w + 3) / 4); glCompressedTexSubImage2D(0xDE1, l, 0, 0, w, w, D[d].f, b * b * D[d].b, px); }); }
    { glBindTexture(0xDE1, id[40]); M("640x480 TexStorage 10 niveles", 1, glTexStorage2DEXT(0xDE1, 10, 0x8058, 640, 480)); for (int l = 0; l < 10; l++) { char tx[80]; snprintf(tx, 80, "   nivel %d %dx%d", l, mx(640 >> l), mx(480 >> l)); M(tx, 1, glTexSubImage2D(0xDE1, l, 0, 0, mx(640 >> l), mx(480 >> l), f, ub, px)); } M("   glGenerateMipmap sobre TexStorage", 3, glGenerateMipmap(0xDE1)); }
    { glBindTexture(0xDE1, id[41]); M("1024x1024 TexStorage + glGenerateMipmap", 1, glTexStorage2DEXT(0xDE1, 11, 0x8058, 1024, 1024); glTexSubImage2D(0xDE1, 0, 0, 0, 1024, 1024, f, ub, px); glGenerateMipmap(0xDE1)); }
    { const struct { U in, f, t; const char *n; } Q[] = { { 0x8051, 0x1907, ub, "RGB8" }, { 0x8D62, 0x1907, 0x8363, "RGB565" }, { 0x8056, f, 0x8033, "RGBA4" }, { 0x8057, f, 0x8034, "RGB5A1" }, { 0x803C, 0x1906, ub, "ALPHA8" }, { 0x8040, 0x1909, ub, "LUM8" }, { 0x8045, 0x190A, ub, "LA8" }, { 0x93A1, 0x80E1, ub, "BGRA8" }, { 0x8229, 0x1903, ub, "R8" }, { 0x822B, 0x8227, ub, "RG8" }, { 0x881A, f, 0x8D61, "RGBA16F" }, { 0x8814, f, 0x1406, "RGBA32F" }, { 0x822E, 0x1903, 0x1406, "R32F" }, { 0x81A5, 0x1902, 0x1403, "D16" }, { 0x81A6, 0x1902, 0x1405, "D24" }, { 0x88F0, 0x84F9, 0x84FA, "D24S8" }, { 0x81A7, 0x1902, 0x1405, "D32" } }; U z[20]; glGenTextures(20, z);
      for (int q = 0; q < 17; q++) { char tx[80]; glBindTexture(0xDE1, z[q]); snprintf(tx, 80, "TexStorage %s 256 9 niveles", Q[q].n); M(tx, 1, glTexStorage2DEXT(0xDE1, 9, Q[q].in, 256, 256)); snprintf(tx, 80, "   subir %s", Q[q].n); M(tx, 1, glTexSubImage2D(0xDE1, 0, 0, 0, 256, 256, Q[q].f, Q[q].t, px)); } }
    glBindTexture(0xDE1, id[30]); M("RGBA8 1024 11 niveles con TexStorage", 1, glTexStorage2DEXT(0xDE1, 11, 0x8058, 1024, 1024); for (int l = 0; l < 11; l++) glTexSubImage2D(0xDE1, l, 0, 0, 1024 >> l, 1024 >> l, f, ub, px));
    glBindTexture(0xDE1, id[31]); glTexImage2D(0xDE1, 0, f, 1920, 1080, 0, f, ub, 0); M("glCopyTexSubImage2D 1920x1080", 1, glCopyTexSubImage2D(0xDE1, 0, 0, 0, 0, 0, 1920, 1080));
    M("glCopyTexImage2D 1920x1080", 1, glCopyTexImage2D(0xDE1, 0, 0x1907, 0, 0, 1920, 1080, 0)); M("glReadPixels 1920x1080", 1, glReadPixels(0, 0, 1920, 1080, f, ub, px)); M("glDeleteTextures", 1, glDeleteTextures(64, id));
}
