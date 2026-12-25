/* Funciones de GLES2 enlazadas directo con Piglet. gl4es ya usa los nombres gl*, asi que aca se llaman zl* y
   pkg/nombres.py les devuelve el nombre real en la tabla de importes. Autor: MXV9 */
#include "../../SDL_internal.h"
#ifdef __PS4__
#include <string.h>
extern void zlActiveTexture(void);
extern void zlAttachShader(void);
extern void zlBindAttribLocation(void);
extern void zlBindBuffer(void);
extern void zlBindFramebuffer(void);
extern void zlBindRenderbuffer(void);
extern void zlBindTexture(void);
extern void zlBlendColor(void);
extern void zlBlendEquation(void);
extern void zlBlendEquationSeparate(void);
extern void zlBlendFunc(void);
extern void zlBlendFuncSeparate(void);
extern void zlBufferData(void);
extern void zlBufferSubData(void);
extern void zlCheckFramebufferStatus(void);
extern void zlClear(void);
extern void zlClearColor(void);
extern void zlClearDepthf(void);
extern void zlClearStencil(void);
extern void zlColorMask(void);
extern void zlCompileShader(void);
extern void zlCompressedTexImage2D(void);
extern void zlCompressedTexSubImage2D(void);
extern void zlCopyTexImage2D(void);
extern void zlCopyTexSubImage2D(void);
extern void zlCreateProgram(void);
extern void zlCreateShader(void);
extern void zlCullFace(void);
extern void zlDeleteBuffers(void);
extern void zlDeleteFramebuffers(void);
extern void zlDeleteProgram(void);
extern void zlDeleteRenderbuffers(void);
extern void zlDeleteShader(void);
extern void zlDeleteTextures(void);
extern void zlDepthFunc(void);
extern void zlDepthMask(void);
extern void zlDepthRangef(void);
extern void zlDetachShader(void);
extern void zlDisable(void);
extern void zlDisableVertexAttribArray(void);
extern void zlDrawArrays(void);
extern void zlDrawElements(void);
extern void zlEnable(void);
extern void zlEnableVertexAttribArray(void);
extern void zlFinish(void);
extern void zlFlush(void);
extern void zlFramebufferRenderbuffer(void);
extern void zlFramebufferTexture2D(void);
extern void zlFrontFace(void);
extern void zlGenBuffers(void);
extern void zlGenFramebuffers(void);
extern void zlGenRenderbuffers(void);
extern void zlGenTextures(void);
extern void zlGenerateMipmap(void);
extern void zlGetActiveAttrib(void);
extern void zlGetActiveUniform(void);
extern void zlGetAttachedShaders(void);
extern void zlGetAttribLocation(void);
extern void zlGetBooleanv(void);
extern void zlGetBufferParameteriv(void);
extern void zlGetError(void);
extern void zlGetFloatv(void);
extern void zlGetFramebufferAttachmentParameteriv(void);
extern void zlGetIntegerv(void);
extern void zlGetProgramInfoLog(void);
extern void zlGetProgramiv(void);
extern void zlGetRenderbufferParameteriv(void);
extern void zlGetShaderInfoLog(void);
extern void zlGetShaderPrecisionFormat(void);
extern void zlGetShaderSource(void);
extern void zlGetShaderiv(void);
extern void zlGetString(void);
extern void zlGetTexParameterfv(void);
extern void zlGetTexParameteriv(void);
extern void zlGetUniformLocation(void);
extern void zlGetUniformfv(void);
extern void zlGetUniformiv(void);
extern void zlGetVertexAttribPointerv(void);
extern void zlGetVertexAttribfv(void);
extern void zlGetVertexAttribiv(void);
extern void zlHint(void);
extern void zlIsBuffer(void);
extern void zlIsEnabled(void);
extern void zlIsFramebuffer(void);
extern void zlIsProgram(void);
extern void zlIsRenderbuffer(void);
extern void zlIsShader(void);
extern void zlIsTexture(void);
extern void zlLineWidth(void);
extern void zlLinkProgram(void);
extern void zlPixelStorei(void);
extern void zlPolygonOffset(void);
extern void zlReadPixels(void);
extern void zlReleaseShaderCompiler(void);
extern void zlRenderbufferStorage(void);
extern void zlSampleCoverage(void);
extern void zlScissor(void);
extern void zlShaderBinary(void);
extern void zlShaderSource(void);
extern void zlStencilFunc(void);
extern void zlStencilFuncSeparate(void);
extern void zlStencilMask(void);
extern void zlStencilMaskSeparate(void);
extern void zlStencilOp(void);
extern void zlStencilOpSeparate(void);
extern void zlTexImage2D(void);
extern void zlTexParameterf(void);
extern void zlTexParameterfv(void);
extern void zlTexParameteri(void);
extern void zlTexParameteriv(void);
extern void zlTexSubImage2D(void);
extern void zlUniform1f(void);
extern void zlUniform1fv(void);
extern void zlUniform1i(void);
extern void zlUniform1iv(void);
extern void zlUniform2f(void);
extern void zlUniform2fv(void);
extern void zlUniform2i(void);
extern void zlUniform2iv(void);
extern void zlUniform3f(void);
extern void zlUniform3fv(void);
extern void zlUniform3i(void);
extern void zlUniform3iv(void);
extern void zlUniform4f(void);
extern void zlUniform4fv(void);
extern void zlUniform4i(void);
extern void zlUniform4iv(void);
extern void zlUniformMatrix2fv(void);
extern void zlUniformMatrix3fv(void);
extern void zlUniformMatrix4fv(void);
extern void zlUseProgram(void);
extern void zlValidateProgram(void);
extern void zlVertexAttrib1f(void);
extern void zlVertexAttrib1fv(void);
extern void zlVertexAttrib2f(void);
extern void zlVertexAttrib2fv(void);
extern void zlVertexAttrib3f(void);
extern void zlVertexAttrib3fv(void);
extern void zlVertexAttrib4f(void);
extern void zlVertexAttrib4fv(void);
extern void zlVertexAttribPointer(void);
extern void zlViewport(void);
static const struct { const char *nombre; void (*f)(void); } T[] = {
    { "glActiveTexture", zlActiveTexture },
    { "glAttachShader", zlAttachShader },
    { "glBindAttribLocation", zlBindAttribLocation },
    { "glBindBuffer", zlBindBuffer },
    { "glBindFramebuffer", zlBindFramebuffer },
    { "glBindRenderbuffer", zlBindRenderbuffer },
    { "glBindTexture", zlBindTexture },
    { "glBlendColor", zlBlendColor },
    { "glBlendEquation", zlBlendEquation },
    { "glBlendEquationSeparate", zlBlendEquationSeparate },
    { "glBlendFunc", zlBlendFunc },
    { "glBlendFuncSeparate", zlBlendFuncSeparate },
    { "glBufferData", zlBufferData },
    { "glBufferSubData", zlBufferSubData },
    { "glCheckFramebufferStatus", zlCheckFramebufferStatus },
    { "glClear", zlClear },
    { "glClearColor", zlClearColor },
    { "glClearDepthf", zlClearDepthf },
    { "glClearStencil", zlClearStencil },
    { "glColorMask", zlColorMask },
    { "glCompileShader", zlCompileShader },
    { "glCompressedTexImage2D", zlCompressedTexImage2D },
    { "glCompressedTexSubImage2D", zlCompressedTexSubImage2D },
    { "glCopyTexImage2D", zlCopyTexImage2D },
    { "glCopyTexSubImage2D", zlCopyTexSubImage2D },
    { "glCreateProgram", zlCreateProgram },
    { "glCreateShader", zlCreateShader },
    { "glCullFace", zlCullFace },
    { "glDeleteBuffers", zlDeleteBuffers },
    { "glDeleteFramebuffers", zlDeleteFramebuffers },
    { "glDeleteProgram", zlDeleteProgram },
    { "glDeleteRenderbuffers", zlDeleteRenderbuffers },
    { "glDeleteShader", zlDeleteShader },
    { "glDeleteTextures", zlDeleteTextures },
    { "glDepthFunc", zlDepthFunc },
    { "glDepthMask", zlDepthMask },
    { "glDepthRangef", zlDepthRangef },
    { "glDetachShader", zlDetachShader },
    { "glDisable", zlDisable },
    { "glDisableVertexAttribArray", zlDisableVertexAttribArray },
    { "glDrawArrays", zlDrawArrays },
    { "glDrawElements", zlDrawElements },
    { "glEnable", zlEnable },
    { "glEnableVertexAttribArray", zlEnableVertexAttribArray },
    { "glFinish", zlFinish },
    { "glFlush", zlFlush },
    { "glFramebufferRenderbuffer", zlFramebufferRenderbuffer },
    { "glFramebufferTexture2D", zlFramebufferTexture2D },
    { "glFrontFace", zlFrontFace },
    { "glGenBuffers", zlGenBuffers },
    { "glGenFramebuffers", zlGenFramebuffers },
    { "glGenRenderbuffers", zlGenRenderbuffers },
    { "glGenTextures", zlGenTextures },
    { "glGenerateMipmap", zlGenerateMipmap },
    { "glGetActiveAttrib", zlGetActiveAttrib },
    { "glGetActiveUniform", zlGetActiveUniform },
    { "glGetAttachedShaders", zlGetAttachedShaders },
    { "glGetAttribLocation", zlGetAttribLocation },
    { "glGetBooleanv", zlGetBooleanv },
    { "glGetBufferParameteriv", zlGetBufferParameteriv },
    { "glGetError", zlGetError },
    { "glGetFloatv", zlGetFloatv },
    { "glGetFramebufferAttachmentParameteriv", zlGetFramebufferAttachmentParameteriv },
    { "glGetIntegerv", zlGetIntegerv },
    { "glGetProgramInfoLog", zlGetProgramInfoLog },
    { "glGetProgramiv", zlGetProgramiv },
    { "glGetRenderbufferParameteriv", zlGetRenderbufferParameteriv },
    { "glGetShaderInfoLog", zlGetShaderInfoLog },
    { "glGetShaderPrecisionFormat", zlGetShaderPrecisionFormat },
    { "glGetShaderSource", zlGetShaderSource },
    { "glGetShaderiv", zlGetShaderiv },
    { "glGetString", zlGetString },
    { "glGetTexParameterfv", zlGetTexParameterfv },
    { "glGetTexParameteriv", zlGetTexParameteriv },
    { "glGetUniformLocation", zlGetUniformLocation },
    { "glGetUniformfv", zlGetUniformfv },
    { "glGetUniformiv", zlGetUniformiv },
    { "glGetVertexAttribPointerv", zlGetVertexAttribPointerv },
    { "glGetVertexAttribfv", zlGetVertexAttribfv },
    { "glGetVertexAttribiv", zlGetVertexAttribiv },
    { "glHint", zlHint },
    { "glIsBuffer", zlIsBuffer },
    { "glIsEnabled", zlIsEnabled },
    { "glIsFramebuffer", zlIsFramebuffer },
    { "glIsProgram", zlIsProgram },
    { "glIsRenderbuffer", zlIsRenderbuffer },
    { "glIsShader", zlIsShader },
    { "glIsTexture", zlIsTexture },
    { "glLineWidth", zlLineWidth },
    { "glLinkProgram", zlLinkProgram },
    { "glPixelStorei", zlPixelStorei },
    { "glPolygonOffset", zlPolygonOffset },
    { "glReadPixels", zlReadPixels },
    { "glReleaseShaderCompiler", zlReleaseShaderCompiler },
    { "glRenderbufferStorage", zlRenderbufferStorage },
    { "glSampleCoverage", zlSampleCoverage },
    { "glScissor", zlScissor },
    { "glShaderBinary", zlShaderBinary },
    { "glShaderSource", zlShaderSource },
    { "glStencilFunc", zlStencilFunc },
    { "glStencilFuncSeparate", zlStencilFuncSeparate },
    { "glStencilMask", zlStencilMask },
    { "glStencilMaskSeparate", zlStencilMaskSeparate },
    { "glStencilOp", zlStencilOp },
    { "glStencilOpSeparate", zlStencilOpSeparate },
    { "glTexImage2D", zlTexImage2D },
    { "glTexParameterf", zlTexParameterf },
    { "glTexParameterfv", zlTexParameterfv },
    { "glTexParameteri", zlTexParameteri },
    { "glTexParameteriv", zlTexParameteriv },
    { "glTexSubImage2D", zlTexSubImage2D },
    { "glUniform1f", zlUniform1f },
    { "glUniform1fv", zlUniform1fv },
    { "glUniform1i", zlUniform1i },
    { "glUniform1iv", zlUniform1iv },
    { "glUniform2f", zlUniform2f },
    { "glUniform2fv", zlUniform2fv },
    { "glUniform2i", zlUniform2i },
    { "glUniform2iv", zlUniform2iv },
    { "glUniform3f", zlUniform3f },
    { "glUniform3fv", zlUniform3fv },
    { "glUniform3i", zlUniform3i },
    { "glUniform3iv", zlUniform3iv },
    { "glUniform4f", zlUniform4f },
    { "glUniform4fv", zlUniform4fv },
    { "glUniform4i", zlUniform4i },
    { "glUniform4iv", zlUniform4iv },
    { "glUniformMatrix2fv", zlUniformMatrix2fv },
    { "glUniformMatrix3fv", zlUniformMatrix3fv },
    { "glUniformMatrix4fv", zlUniformMatrix4fv },
    { "glUseProgram", zlUseProgram },
    { "glValidateProgram", zlValidateProgram },
    { "glVertexAttrib1f", zlVertexAttrib1f },
    { "glVertexAttrib1fv", zlVertexAttrib1fv },
    { "glVertexAttrib2f", zlVertexAttrib2f },
    { "glVertexAttrib2fv", zlVertexAttrib2fv },
    { "glVertexAttrib3f", zlVertexAttrib3f },
    { "glVertexAttrib3fv", zlVertexAttrib3fv },
    { "glVertexAttrib4f", zlVertexAttrib4f },
    { "glVertexAttrib4fv", zlVertexAttrib4fv },
    { "glVertexAttribPointer", zlVertexAttribPointer },
    { "glViewport", zlViewport },
};
extern void *PS4_FuncionTex(const char *);
void *PS4_FuncionGL(const char *nombre)
{
    unsigned i;
    void *p = PS4_FuncionTex(nombre);
    if (p) {
        return p;
    }
    for (i = 0; i < SDL_arraysize(T); i++) {
        if (strcmp(T[i].nombre, nombre) == 0) {
            return (void *)T[i].f;
        }
    }
    return NULL;
}
#endif
