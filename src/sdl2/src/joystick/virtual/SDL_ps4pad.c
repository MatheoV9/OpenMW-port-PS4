/* DualShock 4 para SDL2 en PS4, como mando virtual. Autor: MXV9 */
#include "../../SDL_internal.h"
#ifdef __PS4__
#include "SDL_gamecontroller.h"
#include "SDL_joystick.h"
#include "SDL_events.h"
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>
#include <stdio.h>
#include <string.h>
int sceKernelDlsym(int module, const char *name, void **out);
int PS4_TecladoAbierto(void);

/* Todas las funciones salen de la misma copia del modulo: mezclar copias da "no inicializado". */
static struct
{
    int32_t (*init)(void);
    int32_t (*open)(int32_t, int32_t, int32_t, void *);
    int32_t (*handle)(int32_t, uint32_t, uint32_t);
    int32_t (*read)(int32_t, OrbisPadData *);
    int32_t (*privilege)(int32_t);
    int32_t (*vibrate)(int32_t, const OrbisPadVibeParam *);
    int32_t (*luz)(int32_t, OrbisPadColor *);
} pad;
static int s_handle = -1, s_index = -1;
static uint64_t s_retry;
static SDL_Joystick *s_joy;
static int s_init;

static void pad_open(void)
{
    int first = -1, front = -1, i, users[3];
    if (!s_init) {
        static const char *const names[6] = { "scePadInit", "scePadOpen", "scePadGetHandle", "scePadReadState", "scePadSetProcessPrivilege", "scePadSetVibration" };
        void *p[6] = { 0 };
        char path[128];
        const char *w = sceKernelGetFsSandboxRandomWord();
        OrbisUserServiceInitializeParams u;
        int m, ok;
        s_init = 1;
        snprintf(path, sizeof path, "/%s/common/lib/libScePad.sprx", w ? w : "system");
        m = (int)sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
        ok = m >= 0;
        for (i = 0; i < 6 && ok; i++) {
            ok = sceKernelDlsym(m, names[i], &p[i]) == 0 && p[i];
        }
        if (ok) {
            memcpy(&pad, p, sizeof p);
            sceKernelDlsym(m, "scePadSetLightBar", (void **)&pad.luz);
        } else {
            pad.init = scePadInit; pad.open = scePadOpen; pad.handle = scePadGetHandle;
            pad.read = scePadReadState; pad.privilege = scePadSetProcessPrivilege; pad.vibrate = scePadSetVibration;
        }
        pad.init();
        pad.privilege(1);
        u.priority = 700;
        sceUserServiceInitialize(&u);
    }
    sceUserServiceGetInitialUser(&first);
    sceUserServiceGetForegroundUser(&front);
    users[0] = first; users[1] = front; users[2] = 0xFF;
    for (i = 0; i < 3 && s_handle < 0; i++) {
        if (users[i] < 0) {
            continue;
        }
        s_handle = pad.open(users[i], 0, 0, NULL);
        if (s_handle < 0) {
            s_handle = pad.handle(users[i], 0, 0);
        }
        printf("[PS4] mando del usuario %d -> 0x%08X\n", users[i], (unsigned)s_handle);
    }
}
static Sint16 axis(int v)
{
    v = (v - 128) * 258;
    return (Sint16)(v < -32768 ? -32768 : v > 32767 ? 32767 : v);
}
static void SDLCALL pad_update(void *unused)
{
    static const struct { Uint32 bit; int button; } M[] = {
        { ORBIS_PAD_BUTTON_CROSS, SDL_CONTROLLER_BUTTON_A }, { ORBIS_PAD_BUTTON_CIRCLE, SDL_CONTROLLER_BUTTON_B },
        { ORBIS_PAD_BUTTON_SQUARE, SDL_CONTROLLER_BUTTON_X }, { ORBIS_PAD_BUTTON_TRIANGLE, SDL_CONTROLLER_BUTTON_Y },
        { ORBIS_PAD_BUTTON_TOUCH_PAD, SDL_CONTROLLER_BUTTON_BACK }, { ORBIS_PAD_BUTTON_OPTIONS, SDL_CONTROLLER_BUTTON_START },
        { ORBIS_PAD_BUTTON_L3, SDL_CONTROLLER_BUTTON_LEFTSTICK }, { ORBIS_PAD_BUTTON_R3, SDL_CONTROLLER_BUTTON_RIGHTSTICK },
        { ORBIS_PAD_BUTTON_L1, SDL_CONTROLLER_BUTTON_LEFTSHOULDER }, { ORBIS_PAD_BUTTON_R1, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER },
        { ORBIS_PAD_BUTTON_UP, SDL_CONTROLLER_BUTTON_DPAD_UP }, { ORBIS_PAD_BUTTON_DOWN, SDL_CONTROLLER_BUTTON_DPAD_DOWN },
        { ORBIS_PAD_BUTTON_LEFT, SDL_CONTROLLER_BUTTON_DPAD_LEFT }, { ORBIS_PAD_BUTTON_RIGHT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT } };
    OrbisPadData d;
    unsigned i;
    if (!s_joy && s_index >= 0) {
        s_joy = SDL_JoystickFromInstanceID(SDL_JoystickGetDeviceInstanceID(s_index));
    }
    if (!s_joy) {
        return;
    }
    if (s_handle < 0) {
        const uint64_t now = sceKernelGetProcessTime();
        if (now < s_retry) {
            return;
        }
        s_retry = now + 3000000;
        pad_open();
        if (s_handle < 0) {
            return;
        }
    }
    memset(&d, 0, sizeof d);
    {
        /* con el teclado en pantalla abierto el mando es del teclado; despues espera a que se suelte todo */
        static int s_espera;
        const int r = pad.read(s_handle, &d);
        if (PS4_TecladoAbierto()) {
            s_espera = 1;
        } else if (s_espera && r >= 0 && d.buttons == 0) {
            s_espera = 0;
        }
        if (r < 0 || s_espera) {
            d.connected = 0;
        }
    }
    if (!d.connected) {
        d.buttons = 0;
        d.leftStick.x = d.leftStick.y = d.rightStick.x = d.rightStick.y = 128;
        d.analogButtons.l2 = d.analogButtons.r2 = 0;
    }
    for (i = 0; i < SDL_arraysize(M); i++) {
        SDL_JoystickSetVirtualButton(s_joy, M[i].button, (d.buttons & M[i].bit) ? SDL_PRESSED : SDL_RELEASED);
    }
    SDL_JoystickSetVirtualAxis(s_joy, SDL_CONTROLLER_AXIS_LEFTX, axis(d.leftStick.x));
    SDL_JoystickSetVirtualAxis(s_joy, SDL_CONTROLLER_AXIS_LEFTY, axis(d.leftStick.y));
    SDL_JoystickSetVirtualAxis(s_joy, SDL_CONTROLLER_AXIS_RIGHTX, axis(d.rightStick.x));
    SDL_JoystickSetVirtualAxis(s_joy, SDL_CONTROLLER_AXIS_RIGHTY, axis(d.rightStick.y));
    SDL_JoystickSetVirtualAxis(s_joy, SDL_CONTROLLER_AXIS_TRIGGERLEFT, (Sint16)(d.analogButtons.l2 * 257 - 32768));
    SDL_JoystickSetVirtualAxis(s_joy, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, (Sint16)(d.analogButtons.r2 * 257 - 32768));
}
static int SDLCALL pad_rumble(void *unused, Uint16 low, Uint16 high)
{
    OrbisPadVibeParam v;
    if (s_handle < 0) {
        return -1;
    }
    v.lgMotor = (uint8_t)(low >> 8);
    v.smMotor = (uint8_t)(high >> 8);
    return pad.vibrate(s_handle, &v) < 0 ? -1 : 0;
}
/* Vibracion corta y luz del mando, para el juego. Se apagan desde el lanzador. */
void PS4_Vibrar(int fuerte, int suave, int ms)
{
    const char *v = SDL_getenv("PS4_VIBRA");
    if (s_joy && !(v && *v == '0')) {
        SDL_JoystickRumble(s_joy, (Uint16)(fuerte * 257), (Uint16)(suave * 257), (Uint32)ms);
    }
}
void PS4_Luz(int r, int g, int b)
{
    static int antes = -1;
    const char *v = SDL_getenv("PS4_LUZ");
    OrbisPadColor c;
    if (s_handle < 0 || !pad.luz || (v && *v == '0') || antes == (r << 16 | g << 8 | b)) {
        return;
    }
    antes = r << 16 | g << 8 | b;
    c.r = (uint8_t)r; c.g = (uint8_t)g; c.b = (uint8_t)b; c.a = 255;
    pad.luz(s_handle, &c);
}
void PS4_AttachPad(void)
{
    SDL_VirtualJoystickDesc d;
    /* el lanzador cierra SDL antes de empezar el juego: el mando virtual hay que crearlo de nuevo */
    if (s_index >= 0 && s_index < SDL_NumJoysticks() && SDL_JoystickIsVirtual(s_index)) {
        return;
    }
    s_index = -1;
    s_joy = NULL;
    SDL_zero(d);
    d.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
    d.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
    d.naxes = SDL_CONTROLLER_AXIS_MAX;
    d.nbuttons = SDL_CONTROLLER_BUTTON_DPAD_RIGHT + 1;
    d.vendor_id = 0x054C;
    d.product_id = 0x09CC;
    d.name = "DualShock 4";
    d.Update = pad_update;
    d.Rumble = pad_rumble;
    s_index = SDL_JoystickAttachVirtualEx(&d);
    printf("[PS4] mando virtual: %d %s\n", s_index, s_index < 0 ? SDL_GetError() : "");
}
#endif
