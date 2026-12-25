// Arranque de OpenMW en PS4: registro, busqueda del juego, configuracion y un hilo con pila grande.
// Autor: MXV9
#ifdef __PS4__
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <fcntl.h>
#include <pthread.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

#include "lanzador.hpp"

extern "C"
{
    int32_t sceSystemServiceLoadExec(const char* path, const char* args[]);
    int32_t sceSystemServiceHideSplashScreen(void);
    size_t sceKernelLoadStartModule(const char*, size_t, const void*, uint32_t, void*, int*);
    const char* sceKernelGetFsSandboxRandomWord(void);
    int32_t sceKernelUsleep(unsigned int);
    void PS4_Notify(const char* text);
    void PS4_CandadoFILE(FILE* f);
    extern int PS4_FdRegistro;
    extern int PS4_Vigia[2];
    extern int PS4_Relanzar;
    int Ps4Heap_GetKind(void);
    void Ps4Heap_GetStats(size_t* arena, size_t* used, size_t* peak);
}
int openmwMain(int argc, char** argv);

namespace
{
    constexpr const char* sRoot = "/data/openmw";

    void logMemory(const char* when)
    {
        size_t arena, used, peak;
        Ps4Heap_GetStats(&arena, &used, &peak);
        std::printf("[PS4] memoria (%s): %zu de %zu MiB, tipo %d\n", when, used >> 20, arena >> 20, Ps4Heap_GetKind());
    }

    [[noreturn]] void quit()
    {
        std::fflush(stdout);
        sceSystemServiceLoadExec("exit", nullptr);
        for (;;)
            sceKernelUsleep(1000000);
    }

    [[noreturn]] void stop(const char* text)
    {
        sceSystemServiceHideSplashScreen();
        PS4_Notify(text);
        sceKernelUsleep(8000000);
        quit();
    }

    void* run(void*)
    {
        Lanzador::Rutas paths;
        paths.mBase = sRoot;
        paths.mApp = "/app0/openmw";
        paths.mRaices = { sRoot };
        for (int i = 0; i < 8; ++i)
            paths.mRaices.push_back("/mnt/usb" + std::to_string(i));
        try
        {
            if (!Lanzador::ejecutar(paths))
                stop("OpenMW: no se pudo empezar / could not start. Log: /data/openmw/ps4.log");
        }
        catch (const std::exception& e)
        {
            std::printf("[PS4] error en el lanzador: %s\n", e.what());
            stop((std::string("OpenMW: ") + e.what()).c_str());
        }
        logMemory("despues del lanzador");
        char name[] = "openmw";
        char* argv[] = { name, nullptr };
        const int result = openmwMain(1, argv);
        std::printf("[PS4] OpenMW termino con codigo %d\n", result);
        logMemory("final");
        // Con un error (casi siempre un mod) tambien se vuelve al lanzador, que explica que paso.
        if (result != 0)
            sceKernelUsleep(3000000);
        if (PS4_Relanzar || result != 0)
        {
            std::printf("[PS4] vuelve al lanzador\n");
            std::fflush(stdout);
            const int error = sceSystemServiceLoadExec("/app0/eboot.bin", nullptr);
            std::printf("[PS4] LoadExec 0x%08X\n", static_cast<unsigned>(error));
            sceKernelUsleep(3000000);
        }
        quit();
    }
}

int main()
{
    for (const char* dir : { "/data/openmw", "/data/openmw/auto", "/data/openmw/config", "/data/openmw/userdata",
             "/data/openmw/userdata/data", "/data/openmw/mods", "/data/openmw/cache", "/data/openmw/cache/shaders", "/data/openmw/tmp" })
        mkdir(dir, 0777);
    // freopen del SDK siempre falla: se apunta la salida al archivo a mano (fd esta en 0x78 dentro de FILE).
    // El registro de la vez anterior se guarda: si algo fallo, ahi esta la explicacion.
    std::rename("/data/openmw/ps4.log", "/data/openmw/ps4-anterior.log");
    if (const int log = open("/data/openmw/ps4.log", O_WRONLY | O_CREAT | O_TRUNC, 0666); log >= 0)
    {
        PS4_FdRegistro = log;
        dup2(log, 1);
        dup2(log, 2);
        *reinterpret_cast<int*>(reinterpret_cast<char*>(stdout) + 0x78) = log;
        *reinterpret_cast<int*>(reinterpret_cast<char*>(stderr) + 0x78) = log;
    }
    std::setvbuf(stdout, nullptr, _IOLBF, 1024);
    PS4_CandadoFILE(stdout);
    PS4_CandadoFILE(stderr);
    std::printf("[PS4] OpenMW 0.51 para PS4, prueba 11 (MXV9)\n");
    std::printf("[PS4] detector de caidas: %d %d\n", PS4_Vigia[0], PS4_Vigia[1]);
    logMemory("inicio");
    setenv("TMPDIR", "/data/openmw/tmp", 1);
    setenv("HOME", sRoot, 1);
    setenv("OPENMW_GLES_VERSION", "2", 1);
    setenv("LIBGL_ES", "2", 1);
    setenv("LIBGL_GL", "21", 1);
    setenv("LIBGL_LOGSHADERERROR", "1", 1);
    setenv("OPENMW_DECOMPRESS_TEXTURES", "0", 0);
    const std::string system = std::string("/") + sceKernelGetFsSandboxRandomWord() + "/common/lib/";
    for (const char* name : { "libSceSysCore", "libSceMbus", "libSceIpmi", "libSceSystemService", "libSceUserService",
             "libSceAudioOut", "libScePad" })
    {
        const int handle = static_cast<int>(
            sceKernelLoadStartModule((system + name + ".sprx").c_str(), 0, nullptr, 0, nullptr, nullptr));
        std::printf("[PS4] modulo %s -> 0x%08X\n", name, static_cast<unsigned>(handle));
    }

    pthread_t thread;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 8 * 1024 * 1024);
    if (const int error = pthread_create(&thread, &attr, run, nullptr); error != 0)
    {
        std::printf("[PS4] no se pudo crear el hilo principal: %d\n", error);
        run(nullptr);
    }
    pthread_join(thread, nullptr);
    quit();
}
#endif
