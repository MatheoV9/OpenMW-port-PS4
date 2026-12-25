// Copia las partidas guardadas a un USB y las trae de vuelta, sin borrar nunca nada. Autor: MXV9
#ifndef OPENMW_PS4_LANZADOR_PARTIDAS_H
#define OPENMW_PS4_LANZADOR_PARTIDAS_H
#include <atomic>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

namespace Lanzador
{
    class CopiaPartidas
    {
    public:
        ~CopiaPartidas();
        void empezar(const std::vector<std::string>& usb, const std::filesystem::path& partidas, bool traer);
        bool activo() const { return mHilo.joinable(); }
        bool termino() const { return mTermino; }
        std::string esperar(); // lo que paso, listo para mostrar

    private:
        std::string trabajar(const std::vector<std::string>& usb, const std::filesystem::path& partidas, bool traer);

        std::thread mHilo;
        std::atomic<bool> mTermino{ false };
        std::string mResultado;
    };
}
#endif
