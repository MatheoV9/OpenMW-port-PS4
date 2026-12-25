// Descomprime mods (.7z, .zip, .rar) desde el lanzador. Autor: MXV9
#ifndef OPENMW_PS4_LANZADOR_ARCHIVO_H
#define OPENMW_PS4_LANZADOR_ARCHIVO_H
#include <atomic>
#include <filesystem>
#include <string>
#include <thread>

namespace Lanzador
{
    bool esArchivo(const std::filesystem::path& p);
    // "Patch for Purists-45096-4-0-2-1593803721" -> "Patch for Purists"
    std::string nombreLimpio(const std::string& s);
    // Lo que se anota dentro de la carpeta para saber de que archivo salio.
    std::string firmaArchivo(const std::filesystem::path& p);
    inline constexpr const char* sMarcaArchivo = ".archivo-original";

    class Descompresor
    {
    public:
        ~Descompresor();
        void empezar(const std::filesystem::path& archivo, const std::filesystem::path& mods);
        void cancelar() { mCancelar = true; }
        bool activo() const { return mHilo.joinable(); }
        bool termino() const { return mTermino; }
        void esperar();

        float avance() const { return mAvance; }
        int archivos() const { return mArchivos; }
        // Despues de esperar():
        const std::string& error() const { return mError; } // vacio si salio bien
        const std::filesystem::path& destino() const { return mDestino; }

    private:
        void trabajar();

        std::thread mHilo;
        std::atomic<float> mAvance{ 0.f };
        std::atomic<int> mArchivos{ 0 };
        std::atomic<bool> mCancelar{ false }, mTermino{ false };
        std::filesystem::path mArchivo, mMods, mDestino;
        std::string mError;
    };
}
#endif
