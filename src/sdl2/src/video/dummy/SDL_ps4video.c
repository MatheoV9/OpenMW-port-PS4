/* Driver de video de SDL2 para PS4: una ventana de 1920x1080 con OpenGL ES 2 (Piglet).
   Autor: MXV9. La configuracion de Piglet viene de los ports de alechurri y odiecay (MIT). */
#include "../../SDL_internal.h"
#include "SDL_timer.h"
#include <stdbool.h>
#ifdef __PS4__
#include "SDL_video.h"
#include "../SDL_sysvideo.h"
#include "../../events/SDL_events_c.h"
#include "../../events/SDL_keyboard_c.h"
#include "../../events/SDL_mouse_c.h"
#include <orbis/Pigletv2VSH.h>
#include <orbis/SystemService.h>
#include <orbis/libkernel.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#define PS4_W 1920
#define PS4_H 1080
int scePigletSetShaderCacheConfiguration(const void *);
int sceKernelDlsym(int module, const char *name, void **out);

static int s_piglet = -1;
static EGLDisplay s_display = EGL_NO_DISPLAY;
static EGLConfig s_config;
static EGLSurface s_surface = EGL_NO_SURFACE;
static EGLContext s_context = EGL_NO_CONTEXT;
static int s_frames;

static int load_module(const char *dir, const char *name)
{
    char path[256];
    int start = 0, h;
    snprintf(path, sizeof path, "%s/%s.sprx", dir, name);
    h = (int)sceKernelLoadStartModule(path, 0, NULL, 0, NULL, &start);
    printf("[PS4] modulo %s -> 0x%08X\n", path, (unsigned)h);
    return h;
}
static size_t free_direct(void)
{
    typedef int (*Fn)(off_t, off_t, size_t, off_t *, size_t *);
    off_t at = 0;
    size_t size = 0;
    ((Fn)(void *)sceKernelAvailableDirectMemorySize)(0, (off_t)sceKernelGetDirectMemorySize(), 0, &at, &size);
    return size;
}
/* La primera vez, los modulos se pueden traer en un USB: openmw/modules. Se copian a la consola y despues ya no hace falta. */
static void traer_modulo(const char *nombre)
{
    char a[256], b[256], t[256];
    static char datos[1 << 16];
    int i;
    snprintf(b, sizeof b, "/data/openmw/modules/%s", nombre);
    for (i = 0; i < 8 && access(b, F_OK) != 0; i++) {
        FILE *in, *out;
        size_t n;
        int bien = 1;
        snprintf(a, sizeof a, "/mnt/usb%d/openmw/modules/%s", i, nombre);
        in = fopen(a, "rb");
        if (!in) {
            continue;
        }
        mkdir("/data/openmw/modules", 0777);
        snprintf(t, sizeof t, "%s.tmp", b);
        out = fopen(t, "wb");
        while (out && bien && (n = fread(datos, 1, sizeof datos, in)) > 0) {
            bien = fwrite(datos, 1, n, out) == n;
        }
        bien = bien && out && !ferror(in);
        fclose(in);
        if (out && fclose(out) != 0) {
            bien = 0;
        }
        if (!bien || rename(t, b) != 0) {
            unlink(t);
        }
        printf("[PS4] %s desde %s: %s\n", nombre, a, bien ? "copiado" : "no se pudo copiar");
    }
}
static int PS4_LoadPiglet(void)
{
    static const char *const dirs[] = { "/app0/assets/misc", "/data/openmw/modules", "/data/self/system/common/lib" };
    char path[256];
    int i;
    if (s_piglet >= 0) {
        return 0;
    }
    if (access("/app0/assets/misc/libScePigletv2VSH.sprx", F_OK) != 0) {
        traer_modulo("libScePigletv2VSH.sprx");
        traer_modulo("libSceShaccVSH.sprx");
    }
    for (i = 0; i < 3 && s_piglet < 0; i++) {
        snprintf(path, sizeof path, "%s/libScePigletv2VSH.sprx", dirs[i]);
        if (access(path, F_OK) != 0) {
            continue;
        }
        s_piglet = load_module(dirs[i], "libScePigletv2VSH");
        if (s_piglet >= 0 && load_module(dirs[i], "libSceShaccVSH") < 0) {
            return SDL_SetError("Falta / Missing: /data/openmw/modules/libSceShaccVSH.sprx");
        }
    }
    return s_piglet >= 0 ? 0 : SDL_SetError("Falta / Missing: /data/openmw/modules/libScePigletv2VSH.sprx");
}
extern int PS4_AmpliarVideo(int modulo);
/* Si un arranque no llega a mostrar dos segundos de imagen, el siguiente se hace sin tocar la memoria de Piglet ni usar el
   cache de shaders. "arranque" existe mientras no se sabe si anduvo; "modo-seguro" queda hasta que se borre. */
#define ARRANQUE "/data/openmw/config/arranque"
#define SEGURO "/data/openmw/config/modo-seguro-104"
static int s_seguro;
static void marcar(const char *a) { FILE *f = fopen(a, "w"); if (f) { fputs("1\n", f); fclose(f); } }
static int PS4_InitEGL(void)
{
    static const unsigned S[][5] = { { 128, 512, 236, 8, 700 }, { 128, 512, 208, 4, 700 }, { 128, 512, 208, 1, 700 },
                                     { 64, 128, 208, 1, 0 }, { 64, 128, 176, 1, 0 }, { 64, 128, 64, 1, 0 } };
    static const EGLint D[][2] = { { 24, 8 }, { 24, 0 }, { 16, 0 } };
    const EGLint window_attr[] = { EGL_RENDER_BUFFER, EGL_BACK_BUFFER, EGL_NONE };
    static OrbisPglWindow window;
    EGLint n = 0, major = 0, minor = 0;
    unsigned i;
    int amplia;
    if (s_display != EGL_NO_DISPLAY) {
        return 0;
    }
    if (PS4_LoadPiglet() < 0) {
        return -1;
    }
    s_seguro = access(SEGURO, F_OK) == 0 || access(ARRANQUE, F_OK) == 0;
    marcar(ARRANQUE);
    if (s_seguro) {
        printf("[PS4] modo seguro: el arranque anterior no mostro imagen\n");
    }
    amplia = s_seguro ? 0 : PS4_AmpliarVideo(s_piglet);
    for (i = 0; i < SDL_arraysize(S) && s_display == EGL_NO_DISPLAY; i++) {
        OrbisPglConfig c;
        SDL_bool ok;
        if ((free_direct() >> 20) < S[i][4]) {
            continue;
        }
        memset(&c, 0, sizeof c);
        c.size = sizeof c;
        c.flags = ORBIS_PGL_FLAGS_USE_COMPOSITE_EXT | ORBIS_PGL_FLAGS_USE_FLEXIBLE_MEMORY | 0x60;
        c.processOrder = 1;
        c.systemSharedMemorySize = (uint64_t)S[i][0] << 20;
        c.videoSharedMemorySize = (uint64_t)S[i][1] << 20;
        c.maxMappedFlexibleMemory = (uint64_t)S[i][2] << 20;
        if (amplia) { /* de a 32 MB, dejando lugar para lo compartido y el resto del sistema */
            const uint64_t libre = free_direct(), deja = ((uint64_t)S[i][0] + S[i][1] + 160) << 20;
            const uint64_t tope = libre > deja ? libre - deja : 0;
            printf("[PS4] memoria directa libre: %u MB\n", (unsigned)(libre >> 20));
            if (tope > c.maxMappedFlexibleMemory) {
                c.maxMappedFlexibleMemory = tope < (2048ull << 20) ? tope : 2048ull << 20;
            }
            c.minFlexibleMemoryChunkSize = 32u << 20;
        }
        c.drawCommandBufferSize = c.lcueResourceBufferSize = S[i][3] << 20;
        c.dbgPosCmd_0x40 = PS4_W;
        c.dbgPosCmd_0x44 = PS4_H;
        c.unk_0x5C = 2;
        ok = scePigletSetConfigurationVSH(&c) ? SDL_TRUE : SDL_FALSE;
        printf("[PS4] configuracion de Piglet %u: %d\n", i, (int)ok);
        if (ok) {
            s_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        }
        printf("[PS4] Piglet %u/%u/%u MiB: %s\n", S[i][0], S[i][1], (unsigned)(c.maxMappedFlexibleMemory >> 20), s_display != EGL_NO_DISPLAY ? "listo" : "no");
    }
    if (s_display == EGL_NO_DISPLAY || !eglInitialize(s_display, &major, &minor)) {
        s_display = EGL_NO_DISPLAY;
        return SDL_SetError("Piglet no pudo iniciar");
    }
    printf("[PS4] EGL %d.%d\n", (int)major, (int)minor);
    if (!s_seguro) {   /* Piglet guarda cada shader compilado y la proxima vez lo lee del disco: compilar uno tarda mas de 100 ms */
        struct { uint16_t version, formato; uint8_t activo, depurar, pisar, x; uint32_t clave; char carpeta[256]; } sc;
        memset(&sc, 0, sizeof sc);
        sc.version = 0x64;
        sc.formato = 1;
        sc.activo = 1;
        sc.clave = 1;
        snprintf(sc.carpeta, sizeof sc.carpeta, "%s", "/data/openmw/cache/shaders");
        printf("[PS4] cache de shaders: %d\n", (int)scePigletSetShaderCacheConfiguration(&sc));
    }
    eglBindAPI(EGL_OPENGL_ES_API);
    eglSwapInterval(s_display, 0); /* con 1 algunas consolas se quedan esperando para siempre */
    for (i = 0; i < SDL_arraysize(D); i++) {
        const EGLint a[] = { EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_DEPTH_SIZE, D[i][0],
                             EGL_STENCIL_SIZE, D[i][1], EGL_SAMPLE_BUFFERS, 0, EGL_SAMPLES, 0, EGL_RENDERABLE_TYPE,
                             EGL_OPENGL_ES2_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_NONE };
        if (eglChooseConfig(s_display, a, &s_config, 1, &n) && n >= 1) {
            printf("[PS4] pantalla: profundidad %d, stencil %d\n", D[i][0], D[i][1]);
            break;
        }
    }
    if (n < 1) {
        return SDL_SetError("Piglet no ofrece un modo de pantalla util");
    }
    memset(&window, 0, sizeof window);
    window.uWidth = PS4_W;
    window.uHeight = PS4_H;
    s_surface = eglCreateWindowSurface(s_display, s_config, &window, window_attr);
    if (s_surface == EGL_NO_SURFACE) {
        return SDL_SetError("eglCreateWindowSurface 0x%04X", (unsigned)eglGetError());
    }
    printf("[PS4] superficie lista\n");
    return 0;
}

static int PS4_GL_LoadLibrary(_THIS, const char *path) { return PS4_InitEGL(); }
static void PS4_GL_UnloadLibrary(_THIS) {}
extern void *PS4_FuncionGL(const char *);
static void *PS4_GL_GetProcAddress(_THIS, const char *name)
{
    void *p = PS4_FuncionGL(name);
    if (p) {
        return p;
    }
    if (s_piglet >= 0 && sceKernelDlsym(s_piglet, name, &p) == 0 && p) {
        return p;
    }
    return (void *)eglGetProcAddress(name);
}
static int PS4_GL_MakeCurrent(_THIS, SDL_Window *window, SDL_GLContext ctx)
{
    EGLSurface s = ctx ? s_surface : EGL_NO_SURFACE;
    if (!ctx) {
        /* solo hace falta soltar el contexto si otro hilo lo va a tomar */
        const char *hilos = SDL_getenv("OSG_THREADING");
        if (!hilos || SDL_strcmp(hilos, "DrawThreadPerContext") != 0) {
            return 0;
        }
    }
    if (!eglMakeCurrent(s_display, s, s, ctx ? (EGLContext)ctx : EGL_NO_CONTEXT)) {
        return SDL_SetError("eglMakeCurrent 0x%04X", (unsigned)eglGetError());
    }
    return 0;
}
static SDL_GLContext PS4_GL_CreateContext(_THIS, SDL_Window *window)
{
    const EGLint a[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    if (s_context == EGL_NO_CONTEXT) {
        s_context = eglCreateContext(s_display, s_config, EGL_NO_CONTEXT, a);
        if (s_context == EGL_NO_CONTEXT) {
            SDL_SetError("eglCreateContext 0x%04X", (unsigned)eglGetError());
            return NULL;
        }
        printf("[PS4] contexto listo\n");
    }
    return PS4_GL_MakeCurrent(_this, window, (SDL_GLContext)s_context) < 0 ? NULL : (SDL_GLContext)s_context;
}
static void PS4_GL_DeleteContext(_THIS, SDL_GLContext ctx) {}
static int PS4_GL_SetSwapInterval(_THIS, int interval) { return 0; }
static int PS4_GL_GetSwapInterval(_THIS) { return 0; }
unsigned long PS4_EsperaUs, PS4_Presentados;
static int PS4_GL_SwapWindow(_THIS, SDL_Window *window)
{
    const Uint64 antes = SDL_GetPerformanceCounter();
    const int bien = eglSwapBuffers(s_display, s_surface);
    PS4_EsperaUs += (unsigned long)((SDL_GetPerformanceCounter() - antes) * 1000000 / SDL_GetPerformanceFrequency());
    PS4_Presentados++;
    if (!bien) {
        return SDL_SetError("eglSwapBuffers 0x%04X", (unsigned)eglGetError());
    }
    if (s_frames == 120) {
        if (s_seguro) {
            marcar(SEGURO);
        }
        unlink(ARRANQUE);
    }
    if (s_frames++ == 0) {
        sceSystemServiceHideSplashScreen();
        printf("[PS4] primer cuadro en pantalla\n");
    }
    return 0;
}
static void PS4_GL_DefaultProfileConfig(_THIS, int *mask, int *major, int *minor)
{
    *mask = SDL_GL_CONTEXT_PROFILE_ES;
    *major = 2;
    *minor = 0;
}

static int PS4_VideoInit(_THIS)
{
    SDL_DisplayMode m;
    SDL_zero(m);
    m.format = SDL_PIXELFORMAT_RGB888;
    m.w = PS4_W;
    m.h = PS4_H;
    m.refresh_rate = 60;
    if (SDL_AddBasicVideoDisplay(&m) < 0) {
        return -1;
    }
    SDL_AddDisplayMode(&_this->displays[0], &m);
    return 0;
}
static void PS4_VideoQuit(_THIS) {}
extern void PS4_AbrirTeclado(_THIS);
extern void PS4_AtenderTeclado(_THIS);
static void PS4_PumpEvents(_THIS) { PS4_AtenderTeclado(_this); }
static SDL_bool PS4_HasScreenKeyboard(_THIS) { return SDL_TRUE; }
/* SDL y el juego lo piden tambien al arrancar: el teclado solo tiene sentido con algo ya dibujado en pantalla */
static void PS4_StartTextInput(_THIS)
{
    if (_this->windows && s_frames > 0) {
        PS4_AbrirTeclado(_this);
    }
}
static void PS4_StopTextInput(_THIS) {}
static int PS4_CreateWindow(_THIS, SDL_Window *w)
{
    w->x = w->y = 0;
    w->w = PS4_W;
    w->h = PS4_H;
    w->flags |= SDL_WINDOW_SHOWN;
    SDL_SetMouseFocus(w);
    SDL_SetKeyboardFocus(w);
    return 0;
}
static void PS4_SetWindowSize(_THIS, SDL_Window *w)
{
    w->w = PS4_W;
    w->h = PS4_H;
}
static void PS4_WindowNothing(_THIS, SDL_Window *w) {}
static void PS4_DeleteDevice(SDL_VideoDevice *d) { SDL_free(d); }
static SDL_VideoDevice *PS4_CreateDevice(void)
{
    SDL_VideoDevice *d = (SDL_VideoDevice *)SDL_calloc(1, sizeof *d);
    if (!d) {
        SDL_OutOfMemory();
        return NULL;
    }
    d->VideoInit = PS4_VideoInit;
    d->VideoQuit = PS4_VideoQuit;
    d->PumpEvents = PS4_PumpEvents;
    d->HasScreenKeyboardSupport = PS4_HasScreenKeyboard;
    d->StartTextInput = PS4_StartTextInput;
    d->StopTextInput = PS4_StopTextInput;
    d->CreateSDLWindow = PS4_CreateWindow;
    d->SetWindowSize = PS4_SetWindowSize;
    d->ShowWindow = PS4_WindowNothing;
    d->DestroyWindow = PS4_WindowNothing;
    d->GL_LoadLibrary = PS4_GL_LoadLibrary;
    d->GL_UnloadLibrary = PS4_GL_UnloadLibrary;
    d->GL_GetProcAddress = PS4_GL_GetProcAddress;
    d->GL_CreateContext = PS4_GL_CreateContext;
    d->GL_MakeCurrent = PS4_GL_MakeCurrent;
    d->GL_SetSwapInterval = PS4_GL_SetSwapInterval;
    d->GL_GetSwapInterval = PS4_GL_GetSwapInterval;
    d->GL_SwapWindow = PS4_GL_SwapWindow;
    d->GL_DeleteContext = PS4_GL_DeleteContext;
    d->GL_DefaultProfileConfig = PS4_GL_DefaultProfileConfig;
    d->free = PS4_DeleteDevice;
    return d;
}
/* Los mensajes de error de SDL salen como notificacion de la consola. */
void PS4_Notify(const char *text)
{
    OrbisNotificationRequest r;
    memset(&r, 0, sizeof r);
    r.type = NotificationRequest;
    r.targetId = -1;
    snprintf(r.message, sizeof r.message, "%s", text);
    sceKernelSendNotificationRequest(0, &r, sizeof r, 0);
    printf("[AVISO] %s\n", text);
}
static int PS4_ShowMessageBox(const SDL_MessageBoxData *data, int *button)
{
    char text[900];
    snprintf(text, sizeof text, "%s\n%s", data->title ? data->title : "OpenMW", data->message ? data->message : "");
    sceSystemServiceHideSplashScreen();
    PS4_Notify(text);
    if (button) {
        *button = data->numbuttons > 0 ? data->buttons[0].buttonid : 0;
    }
    return 0;
}
VideoBootStrap PS4_bootstrap = { "ps4", "PS4 (Piglet)", PS4_CreateDevice, PS4_ShowMessageBox };
#endif
