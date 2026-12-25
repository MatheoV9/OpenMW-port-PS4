// Autor: MXV9
#include "lanzador_partidas.hpp"
#include "idioma.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <system_error>

namespace Lanzador
{
    namespace fs = std::filesystem;
    using Idioma::T;

    namespace
    {
        bool leer(const fs::path& p, std::string& datos)
        {
            std::ifstream in(p, std::ios::binary);
            datos.assign(std::istreambuf_iterator<char>(in), {});
            return in.good() || in.eof();
        }

        // Escribe aparte y cambia el nombre al final: si se saca el USB a la mitad no queda una partida cortada.
        bool escribir(const fs::path& p, const std::string& datos)
        {
            const fs::path nuevo = p.string() + ".tmp";
            {
                std::ofstream out(nuevo, std::ios::binary | std::ios::trunc);
                out.write(datos.data(), static_cast<std::streamsize>(datos.size()));
                out.flush();
                if (!out)
                {
                    out.close();
                    std::remove(nuevo.c_str());
                    return false;
                }
            }
            std::string control;
            if (!leer(nuevo, control) || control != datos)
            {
                std::remove(nuevo.c_str());
                return false;
            }
            if (std::rename(nuevo.c_str(), p.c_str()) == 0)
                return true;
            // En algunos formatos de USB no se puede cambiar el nombre sobre un archivo que existe.
            std::remove(p.c_str());
            return std::rename(nuevo.c_str(), p.c_str()) == 0;
        }
    }

    CopiaPartidas::~CopiaPartidas()
    {
        if (mHilo.joinable())
            mHilo.join();
    }

    void CopiaPartidas::empezar(const std::vector<std::string>& usb, const fs::path& partidas, bool traer)
    {
        if (mHilo.joinable())
            return;
        mTermino = false;
        mHilo = std::thread([=, this] {
            try
            {
                mResultado = trabajar(usb, partidas, traer);
            }
            catch (const std::exception& e)
            {
                mResultado = T("No se pudo copiar: {}", std::string(e.what()));
            }
            mTermino = true;
        });
    }

    std::string CopiaPartidas::esperar()
    {
        mHilo.join();
        return mResultado;
    }

    std::string CopiaPartidas::trabajar(const std::vector<std::string>& usb, const fs::path& partidas, bool traer)
    {
        std::error_code e;
        fs::path enUsb;
        for (const std::string& u : usb)
        {
            const fs::path carpeta = fs::path(u) / "openmw" / "saves";
            if (traer)
            {
                if (fs::is_directory(carpeta, e))
                {
                    enUsb = carpeta;
                    break;
                }
                continue;
            }
            if (!fs::is_directory(u, e))
                continue;
            fs::create_directories(carpeta, e);
            // La carpeta /mnt/usbN puede existir sin que haya un USB: solo sirve si deja escribir.
            const fs::path prueba = carpeta / "prueba.tmp";
            if (escribir(prueba, "1"))
            {
                std::remove(prueba.c_str());
                enUsb = carpeta;
                break;
            }
        }
        if (enUsb.empty())
            return T(traer ? "No encontré partidas en openmw/saves de ningún USB." : "No encontré un USB donde se pueda escribir. Tiene que ser exFAT o FAT32.");

        const fs::path origen = traer ? enUsb : partidas, destino = traer ? partidas : enUsb;
        int copiadas = 0, iguales = 0;
        for (fs::directory_iterator dir(origen, e), fin; !e && dir != fin; dir.increment(e))
        {
            std::error_code e2;
            if (!dir->is_directory(e2))
                continue;
            for (fs::directory_iterator it(dir->path(), e2), f; !e2 && it != f; it.increment(e2))
            {
                const fs::path& a = it->path();
                if (a.extension() != ".omwsave")
                    continue;
                std::string datos, otros;
                if (!leer(a, datos) || datos.empty())
                    return T("No se pudo leer {}.", a.filename().string());
                const fs::path carpeta = destino / dir->path().filename();
                std::error_code e3;
                fs::create_directories(carpeta, e3);
                fs::path b = carpeta / a.filename();
                if (fs::exists(b, e3))
                {
                    if (leer(b, otros) && otros == datos)
                    {
                        ++iguales;
                        continue;
                    }
                    if (traer) // la de la consola no se toca: la del USB queda al lado, con otro nombre
                    {
                        b = carpeta / (a.stem().string() + " - USB.omwsave");
                        if (leer(b, otros) && otros == datos)
                        {
                            ++iguales;
                            continue;
                        }
                    }
                    else // en el USB se conserva tambien la copia anterior
                    {
                        const std::string vieja = b.string() + ".bak";
                        std::remove(vieja.c_str());
                        std::rename(b.c_str(), vieja.c_str());
                    }
                }
                if (!escribir(b, datos))
                    return T("No se pudo escribir {}.", b.filename().string());
                ++copiadas;
            }
            if (e2)
                return T("No se pudo copiar: {}", e2.message());
        }
        if (e)
            return T("No se pudo copiar: {}", e.message());
        std::printf("[lanzador] partidas %s: %d copiadas, %d iguales, %s\n", traer ? "traidas" : "guardadas", copiadas, iguales, enUsb.c_str());
        if (copiadas == 0)
            return T(iguales == 0 ? "No hay partidas para copiar." : "Ya estaba todo copiado.");
        return T(copiadas == 1 ? "1 partida copiada." : "{} partidas copiadas.", std::to_string(copiadas));
    }
}
