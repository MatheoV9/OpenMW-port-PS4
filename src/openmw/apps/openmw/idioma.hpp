// Idioma del lanzador y del menu de graficos: los textos estan escritos en español y aca esta su version en ingles.
// Language of the launcher and the graphics menu: texts are written in Spanish and this file holds the English ones.
// Autor: MXV9
#ifndef OPENMW_PS4_IDIOMA_H
#define OPENMW_PS4_IDIOMA_H
#include <cstdio>
#include <string>
#include <string_view>
#include <unordered_map>

namespace Idioma
{
    inline bool& ingles()
    {
        static bool en = false;
        return en;
    }

    inline const std::unordered_map<std::string_view, const char*>& tabla()
    {
        static const std::unordered_map<std::string_view, const char*> t{
#include "idioma_en.inc"
        };
        return t;
    }

    /// El texto en el idioma elegido. Lo que no esta en la tabla (nombres de mods, numeros) queda igual.
    inline std::string T(std::string_view es)
    {
        if (ingles())
            if (const auto it = tabla().find(es); it != tabla().end())
                return it->second;
        return std::string(es);
    }

    /// Lo mismo, con los datos en el lugar de cada {}.
    template <class... S>
    std::string T(std::string_view es, const S&... datos)
    {
        std::string r = T(es);
        std::size_t desde = 0;
        const auto poner = [&](const std::string& d) {
            const auto i = r.find("{}", desde);
            if (i == std::string::npos)
                return;
            r.replace(i, 2, d);
            desde = i + d.size();
        };
        (poner(std::string(datos)), ...);
        return r;
    }
}
#endif
