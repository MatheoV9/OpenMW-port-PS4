// Lanzador para PS4: opciones graficas, del juego y mods, todo con el mando. Autor: MXV9
#ifndef OPENMW_PS4_LANZADOR_H
#define OPENMW_PS4_LANZADOR_H
#include <string>
#include <vector>

namespace Lanzador
{
    struct Rutas
    {
        std::string mBase; // carpeta con config, mods y auto
        std::string mApp; // carpeta de solo lectura con fuente.bin y resources
        std::vector<std::string> mRaices; // donde buscar Morrowind y mods
    };

    // Muestra la pantalla y, cuando el usuario elige jugar, deja escritos openmw.cfg y settings.cfg.
    // Devuelve false si hay que cerrar el programa.
    bool ejecutar(const Rutas& rutas);

    // Lo mismo sin pantalla: usa lo ultimo que se guardo. Sirve si no se pudo abrir la pantalla.
    bool prepararSinPantalla(const Rutas& rutas, std::string& error);
}
#endif
