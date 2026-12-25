/* Teclado en pantalla de la PS4 para SDL2. Si algo falla queda como antes: sin teclado. Autor: MXV9 */
#include "../../SDL_internal.h"
#include <stdbool.h>
#ifdef __PS4__
#include "../SDL_sysvideo.h"
#include "../../events/SDL_keyboard_c.h"
#include <orbis/ImeDialog.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
int sceKernelDlsym(int module, const char *name, void **out);

static struct
{
    int32_t (*init)(const OrbisImeDialogSetting *, void *);
    int32_t (*status)(void);
    int32_t (*result)(OrbisDialogResult *);
    int32_t (*term)(void);
} ime;
static int s_estado; /* 0 sin probar, 1 listo, -1 no hay */
static int s_abierto;
static uint16_t s_texto[128], s_titulo[] = { 'O', 'p', 'e', 'n', 'M', 'W', 0 };

/* Si la consola se cae al abrir el teclado, esta marca queda en el disco y la proxima vez ya no se intenta. */
#define MARCA "/data/openmw/config/teclado-fallo.txt"
void PS4_Notify(const char *text);
static int s_marca; /* cuadros que faltan para dar por bueno el teclado */
static void marcar(void)
{
    int f = open(MARCA, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (f >= 0) {
        static const char t[] = "El teclado de la consola cerro el juego. Borra este archivo para volver a probarlo.\n";
        if (write(f, t, sizeof t - 1) < 0) { }
        fsync(f);
        close(f);
    }
}
static int modulo(const char *nombre)
{
    char path[128];
    const char *w = sceKernelGetFsSandboxRandomWord();
    int h;
    snprintf(path, sizeof path, "/%s/common/lib/%s.sprx", w ? w : "system", nombre);
    h = (int)sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
    printf("[PS4] modulo %s -> 0x%08X\n", nombre, (unsigned)h);
    return h;
}
static int preparar(void)
{
    static const char *const n[4] = { "sceImeDialogInit", "sceImeDialogGetStatus", "sceImeDialogGetResult", "sceImeDialogTerm" };
    void *p[4] = { 0 }, *f = NULL;
    int m, i;
    if (s_estado) {
        return s_estado > 0;
    }
    s_estado = -1;
    if (access(MARCA, F_OK) == 0) {
        printf("[PS4] teclado apagado: la vez anterior cerro el juego (" MARCA ")\n");
        return 0;
    }
    marcar();
    m = modulo("libSceSysmodule");
    if (m >= 0 && sceKernelDlsym(m, "sceSysmoduleLoadModule", &f) == 0 && f) {
        printf("[PS4] teclado: pido el modulo\n");
        printf("[PS4] teclado: 0x%08X\n", (unsigned)((int32_t(*)(uint16_t))f)(0x0096)); /* IME_DIALOG */
    }
    f = NULL;
    m = modulo("libSceCommonDialog");
    if (m >= 0 && sceKernelDlsym(m, "sceCommonDialogInitialize", &f) == 0 && f) {
        printf("[PS4] teclado: ventanas 0x%08X\n", (unsigned)((int32_t(*)(void))f)());
    }
    m = modulo("libSceImeDialog");
    for (i = 0; i < 4; i++) {
        if (m < 0 || sceKernelDlsym(m, n[i], &p[i]) != 0 || !p[i]) {
            printf("[PS4] sin teclado en pantalla\n");
            unlink(MARCA);
            return 0;
        }
    }
    memcpy(&ime, p, sizeof p);
    s_estado = 1;
    return 1;
}
int PS4_TecladoAbierto(void) { return s_abierto; }
void PS4_AbrirTeclado(_THIS)
{
    OrbisImeDialogSetting s;
    int32_t r;
    if (s_abierto || !preparar()) {
        return;
    }
    memset(&s, 0, sizeof s);
    memset(s_texto, 0, sizeof s_texto);
    sceUserServiceGetInitialUser(&s.userId);
    s.type = ORBIS_TYPE_DEFAULT;
    s.enterLabel = ORBIS_BUTTON_LABEL_DEFAULT;
    s.maxTextLength = SDL_arraysize(s_texto) - 1;
    s.inputTextBuffer = (void *)s_texto;
    s.posx = 960.0f;
    s.posy = 540.0f;
    s.horizontalAlignment = ORBIS_H_CENTER;
    s.verticalAlignment = ORBIS_V_CENTER;
    s.title = (void *)s_titulo;
    r = ime.init(&s, NULL);
    printf("[PS4] teclado en pantalla -> 0x%08X\n", (unsigned)r);
    s_abierto = r >= 0;
    s_marca = 120;
    if (!s_abierto) {
        unlink(MARCA);
    }
}
static void tecla(SDL_Scancode c)
{
    SDL_SendKeyboardKey(SDL_PRESSED, c);
    SDL_SendKeyboardKey(SDL_RELEASED, c);
}
void PS4_AtenderTeclado(_THIS)
{
    OrbisDialogResult r;
    int i;
    if (s_marca > 0 && --s_marca == 0) {
        unlink(MARCA);
    }
    if (!s_abierto || ime.status() != ORBIS_DIALOG_STATUS_STOPPED) {
        return;
    }
    memset(&r, 0, sizeof r);
    ime.result(&r);
    ime.term();
    s_abierto = 0;
    if (r.endstatus != ORBIS_DIALOG_OK || !s_texto[0]) {
        return;
    }
    /* reemplaza lo que habia en el campo */
    tecla(SDL_SCANCODE_END);
    for (i = 0; i < 64; i++) {
        tecla(SDL_SCANCODE_BACKSPACE);
    }
    for (i = 0; i < (int)SDL_arraysize(s_texto) && s_texto[i]; i++) {
        const unsigned c = s_texto[i];
        char u[4] = { 0 };
        if (c < 0x20 || (c >= 0xD800 && c < 0xE000)) {
            continue; /* controles y emojis: el juego no los tiene en su letra */
        }
        if (c < 0x80) {
            u[0] = (char)c;
        } else if (c < 0x800) {
            u[0] = (char)(0xC0 | (c >> 6));
            u[1] = (char)(0x80 | (c & 0x3F));
        } else {
            u[0] = (char)(0xE0 | (c >> 12));
            u[1] = (char)(0x80 | ((c >> 6) & 0x3F));
            u[2] = (char)(0x80 | (c & 0x3F));
        }
        SDL_SendKeyboardText(u);
    }
}
#endif
