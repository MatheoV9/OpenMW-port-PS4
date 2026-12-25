// Cuenta llamadas y tiempo de cada funcion de Piglet (CUENTA=1). Generado.
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>
extern void *real_exp(const char *); extern void LL(const char *, ...);
typedef long L; typedef L (*Fn)(L, L, L, L, L, L, L, L, L, double, double, double, double, double);
static struct { const char *n; Fn f; unsigned long c, t; } Q[] = {
{ "glTexImage2D" },
{ "glTexSubImage2D" },
{ "glCompressedTexImage2D" },
{ "glCompressedTexSubImage2D" },
{ "glTexStorage2DEXT" },
{ "glGenerateMipmap" },
{ "glCopyTexImage2D" },
{ "glCopyTexSubImage2D" },
{ "glReadPixels" },
{ "glCompileShader" },
{ "glLinkProgram" },
{ "glUseProgram" },
{ "glFinish" },
{ "glFlush" },
{ "glDrawArrays" },
{ "glDrawElements" },
{ "glBufferData" },
{ "glBufferSubData" },
{ "glBindFramebuffer" },
{ "glCheckFramebufferStatus" },
{ "glFramebufferTexture2D" },
{ "glClear" },
{ "glGetError" },
{ "glGetIntegerv" },
{ "glBindTexture" },
{ "glUniformMatrix4fv" },
{ "glUniform4fv" },
{ "glVertexAttribPointer" },
{ "glBindBuffer" },
{ "glTexParameteri" },
{ "glEnable" },
{ "glDisable" },
{ "glActiveTexture" },
{ "glUniform1i" },
{ "glVertexAttrib4fv" },
{ "glEnableVertexAttribArray" },
{ "glDisableVertexAttribArray" },
{ "glGetProgramiv" },
{ "glGetUniformLocation" },
{ "eglSwapBuffers" },
{ "glDeleteTextures" },
{ "glDrawElementsInstancedEXT" },
{ "glDepthMask" },
{ "glBlendFunc" },
{ "glBlendFuncSeparate" },
{ "glColorMask" },
{ "glDepthFunc" },
{ "glCullFace" },
{ "glFrontFace" },
{ "glStencilFunc" },
{ "glStencilOp" },
{ "glViewport" },
{ "glScissor" },
{ "glPolygonOffset" },
{ "glUniform1f" },
{ "glUniform2fv" },
{ "glUniform3fv" },
{ "glUniformMatrix3fv" },
{ "glProgramBinaryOES" },
{ "glPigletGetShaderBinarySCE" },
{ "glShaderBinary" },
};
static L w0(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[0].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[0].t += __rdtsc() - t; Q[0].c++; return r; }
static L w1(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[1].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[1].t += __rdtsc() - t; Q[1].c++; return r; }
static L w2(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[2].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[2].t += __rdtsc() - t; Q[2].c++; return r; }
static L w3(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[3].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[3].t += __rdtsc() - t; Q[3].c++; return r; }
static L w4(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[4].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[4].t += __rdtsc() - t; Q[4].c++; return r; }
static L w5(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[5].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[5].t += __rdtsc() - t; Q[5].c++; return r; }
static L w6(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[6].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[6].t += __rdtsc() - t; Q[6].c++; return r; }
static L w7(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[7].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[7].t += __rdtsc() - t; Q[7].c++; return r; }
static L w8(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[8].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[8].t += __rdtsc() - t; Q[8].c++; return r; }
static L w9(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[9].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[9].t += __rdtsc() - t; Q[9].c++; return r; }
static L w10(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[10].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[10].t += __rdtsc() - t; Q[10].c++; return r; }
static L w11(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[11].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[11].t += __rdtsc() - t; Q[11].c++; return r; }
static L w12(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[12].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[12].t += __rdtsc() - t; Q[12].c++; return r; }
static L w13(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[13].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[13].t += __rdtsc() - t; Q[13].c++; return r; }
static L w14(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[14].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[14].t += __rdtsc() - t; Q[14].c++; return r; }
static L w15(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[15].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[15].t += __rdtsc() - t; Q[15].c++; return r; }
static L w16(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[16].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[16].t += __rdtsc() - t; Q[16].c++; return r; }
static L w17(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[17].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[17].t += __rdtsc() - t; Q[17].c++; return r; }
static L w18(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[18].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[18].t += __rdtsc() - t; Q[18].c++; return r; }
static L w19(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[19].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[19].t += __rdtsc() - t; Q[19].c++; return r; }
static L w20(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[20].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[20].t += __rdtsc() - t; Q[20].c++; return r; }
static L w21(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[21].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[21].t += __rdtsc() - t; Q[21].c++; return r; }
static L w22(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[22].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[22].t += __rdtsc() - t; Q[22].c++; return r; }
static L w23(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[23].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[23].t += __rdtsc() - t; Q[23].c++; return r; }
static L w24(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[24].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[24].t += __rdtsc() - t; Q[24].c++; return r; }
static L w25(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[25].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[25].t += __rdtsc() - t; Q[25].c++; return r; }
static L w26(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[26].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[26].t += __rdtsc() - t; Q[26].c++; return r; }
static L w27(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[27].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[27].t += __rdtsc() - t; Q[27].c++; return r; }
static L w28(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[28].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[28].t += __rdtsc() - t; Q[28].c++; return r; }
static L w29(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[29].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[29].t += __rdtsc() - t; Q[29].c++; return r; }
static L w30(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[30].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[30].t += __rdtsc() - t; Q[30].c++; return r; }
static L w31(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[31].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[31].t += __rdtsc() - t; Q[31].c++; return r; }
static L w32(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[32].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[32].t += __rdtsc() - t; Q[32].c++; return r; }
static L w33(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[33].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[33].t += __rdtsc() - t; Q[33].c++; return r; }
static L w34(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[34].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[34].t += __rdtsc() - t; Q[34].c++; return r; }
static L w35(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[35].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[35].t += __rdtsc() - t; Q[35].c++; return r; }
static L w36(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[36].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[36].t += __rdtsc() - t; Q[36].c++; return r; }
static L w37(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[37].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[37].t += __rdtsc() - t; Q[37].c++; return r; }
static L w38(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[38].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[38].t += __rdtsc() - t; Q[38].c++; return r; }
static L w39(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[39].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[39].t += __rdtsc() - t; Q[39].c++; return r; }
static L w40(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[40].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[40].t += __rdtsc() - t; Q[40].c++; return r; }
static L w41(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[41].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[41].t += __rdtsc() - t; Q[41].c++; return r; }
static L w42(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[42].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[42].t += __rdtsc() - t; Q[42].c++; return r; }
static L w43(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[43].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[43].t += __rdtsc() - t; Q[43].c++; return r; }
static L w44(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[44].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[44].t += __rdtsc() - t; Q[44].c++; return r; }
static L w45(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[45].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[45].t += __rdtsc() - t; Q[45].c++; return r; }
static L w46(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[46].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[46].t += __rdtsc() - t; Q[46].c++; return r; }
static L w47(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[47].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[47].t += __rdtsc() - t; Q[47].c++; return r; }
static L w48(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[48].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[48].t += __rdtsc() - t; Q[48].c++; return r; }
static L w49(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[49].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[49].t += __rdtsc() - t; Q[49].c++; return r; }
static L w50(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[50].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[50].t += __rdtsc() - t; Q[50].c++; return r; }
static L w51(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[51].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[51].t += __rdtsc() - t; Q[51].c++; return r; }
static L w52(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[52].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[52].t += __rdtsc() - t; Q[52].c++; return r; }
static L w53(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[53].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[53].t += __rdtsc() - t; Q[53].c++; return r; }
static L w54(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[54].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[54].t += __rdtsc() - t; Q[54].c++; return r; }
static L w55(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[55].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[55].t += __rdtsc() - t; Q[55].c++; return r; }
static L w56(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[56].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[56].t += __rdtsc() - t; Q[56].c++; return r; }
static L w57(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[57].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[57].t += __rdtsc() - t; Q[57].c++; return r; }
static L w58(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[58].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[58].t += __rdtsc() - t; Q[58].c++; return r; }
static L w59(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[59].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[59].t += __rdtsc() - t; Q[59].c++; return r; }
static L w60(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { unsigned long t = __rdtsc(); L r = Q[60].f(a, b, c, d, e, g, h, i, j, x, y, z, w, v); Q[60].t += __rdtsc() - t; Q[60].c++; return r; }
static const Fn W[] = { w0, w1, w2, w3, w4, w5, w6, w7, w8, w9, w10, w11, w12, w13, w14, w15, w16, w17, w18, w19, w20, w21, w22, w23, w24, w25, w26, w27, w28, w29, w30, w31, w32, w33, w34, w35, w36, w37, w38, w39, w40, w41, w42, w43, w44, w45, w46, w47, w48, w49, w50, w51, w52, w53, w54, w55, w56, w57, w58, w59, w60 };
static long ultp, cambprog; static L wprog(L a, L b, L c, L d, L e, L g, L h, L i, L j, double x, double y, double z, double w, double v) { if (a != ultp) cambprog++; ultp = a; return ((Fn)real_exp("glUseProgram"))(a, b, c, d, e, g, h, i, j, x, y, z, w, v); }
void *contada(const char *n) { if (!strcmp(n, "glUseProgram")) return wprog; for (unsigned i = 0; i < sizeof Q / sizeof *Q; i++) if (!strcmp(Q[i].n, n)) { Q[i].f = real_exp(n); return Q[i].f ? W[i] : 0; } return real_exp(n); }
void cuentas(int cuadros) { double tot = 0; LL("[cuenta] cambios de programa %.1f/cuadro\n", (double)cambprog / cuadros); cambprog = 0; for (unsigned i = 0; i < sizeof Q / sizeof *Q; i++) { if (Q[i].c && Q[i].t / 2.3e6 / cuadros > 0.004) LL("[cuenta] %-28s %9.1f/cuadro %9.3f ms/cuadro\n", Q[i].n, (double)Q[i].c / cuadros, Q[i].t / 2.3e6 / cuadros); tot += Q[i].t / 2.3e6; Q[i].c = Q[i].t = 0; } LL("[cuenta] total Piglet %.3f ms/cuadro\n", tot / cuadros); }
