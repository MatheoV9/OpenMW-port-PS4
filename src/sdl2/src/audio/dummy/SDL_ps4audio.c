/* Sonido de SDL2 para PS4 con sceAudioOut: 48 kHz estereo de 16 bits. Autor: MXV9 */
#include "../../SDL_internal.h"
#ifdef __PS4__
#include "SDL_audio.h"
#include "../SDL_audio_c.h"
#include "../SDL_sysaudio.h"
#include <orbis/AudioOut.h>
#include <orbis/libkernel.h>
#include <stdio.h>
#ifndef _THIS
#define _THIS SDL_AudioDevice *_this
#endif
struct SDL_PrivateAudioData
{
    int port;
    Uint8 *mix[2];
    int next;
};
static int PS4AUDIO_OpenDevice(_THIS, const char *name)
{
    struct SDL_PrivateAudioData *h = (struct SDL_PrivateAudioData *)SDL_calloc(1, sizeof *h);
    int grain;
    if (!h) {
        return SDL_OutOfMemory();
    }
    _this->hidden = h;
    h->port = -1;
    grain = (_this->spec.samples + 255) / 256 * 256; /* la consola pide multiplos de 256 */
    if (grain < 256) grain = 256;
    if (grain > 1024) grain = 1024;
    _this->spec.freq = 48000;
    _this->spec.format = AUDIO_S16SYS;
    _this->spec.channels = 2;
    _this->spec.samples = (Uint16)grain;
    SDL_CalculateAudioSpec(&_this->spec);
    sceAudioOutInit();
    h->port = sceAudioOutOpen(0xFF, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0, grain, 48000, ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
    printf("[PS4] sonido: puerto 0x%08X, bloque %d\n", (unsigned)h->port, grain);
    if (h->port < 0) {
        return SDL_SetError("sceAudioOutOpen 0x%08X", (unsigned)h->port);
    }
    h->mix[0] = (Uint8 *)SDL_calloc(2, _this->spec.size);
    if (!h->mix[0]) {
        return SDL_OutOfMemory();
    }
    h->mix[1] = h->mix[0] + _this->spec.size;
    return 0;
}
static void PS4AUDIO_PlayDevice(_THIS)
{
    struct SDL_PrivateAudioData *h = _this->hidden;
    if (sceAudioOutOutput(h->port, h->mix[h->next]) < 0) {
        sceKernelUsleep(5000);
    }
    h->next ^= 1;
}
static Uint8 *PS4AUDIO_GetDeviceBuf(_THIS) { return _this->hidden->mix[_this->hidden->next]; }
static void PS4AUDIO_CloseDevice(_THIS)
{
    struct SDL_PrivateAudioData *h = _this->hidden;
    if (h->port >= 0) {
        sceAudioOutOutput(h->port, NULL);
        sceAudioOutClose(h->port);
    }
    SDL_free(h->mix[0]);
    SDL_free(h);
}
static SDL_bool PS4AUDIO_Init(SDL_AudioDriverImpl *impl)
{
    impl->OpenDevice = PS4AUDIO_OpenDevice;
    impl->PlayDevice = PS4AUDIO_PlayDevice;
    impl->GetDeviceBuf = PS4AUDIO_GetDeviceBuf;
    impl->CloseDevice = PS4AUDIO_CloseDevice;
    impl->OnlyHasDefaultOutputDevice = SDL_TRUE;
    return SDL_TRUE;
}
AudioBootStrap PS4AUDIO_bootstrap = { "ps4", "PS4 sceAudioOut", PS4AUDIO_Init, SDL_FALSE };
#endif
