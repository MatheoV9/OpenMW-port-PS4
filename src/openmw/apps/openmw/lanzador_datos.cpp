// Autor: MXV9
#include "lanzador_datos.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <set>
#include <sstream>

#include <components/toutf8/toutf8.hpp>

#include "../mwiniimporter/importer.hpp"
#include "lanzador_archivo.hpp"

namespace Lanzador
{
    std::string minusculas(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    fs::path buscar(const fs::path& dir, const std::string& nombre)
    {
        std::error_code ec;
        const std::string n = minusculas(nombre);
        for (fs::directory_iterator it(dir, ec), fin; !ec && it != fin; it.increment(ec))
            if (minusculas(it->path().filename().string()) == n)
                return it->path();
        return {};
    }

    static std::string extension(const fs::path& p)
    {
        return minusculas(p.extension().string());
    }

    static bool esPlugin(const std::string& e)
    {
        return e == ".esp" || e == ".esm" || e == ".omwaddon" || e == ".omwgame" || e == ".omwscripts";
    }

    static std::string recortar(const std::string& s)
    {
        const auto a = s.find_first_not_of(" \t\r\n");
        return a == std::string::npos ? "" : s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
    }

    static bool esOficial(const std::string& nombre)
    {
        const std::string n = minusculas(nombre);
        return n == "morrowind.esm" || n == "tribunal.esm" || n == "bloodmoon.esm";
    }

    static bool probar(const fs::path& base, Juego& juego)
    {
        for (const fs::path& datos : { buscar(base, "Data Files"), base })
        {
            if (datos.empty() || buscar(datos, "Morrowind.esm").empty())
                continue;
            juego.mDatos = datos;
            for (const fs::path& dir : { base, datos, datos.parent_path() })
                if (juego.mIni.empty())
                    juego.mIni = buscar(dir, "Morrowind.ini");
            for (const char* n : { "Morrowind.esm", "Tribunal.esm", "Bloodmoon.esm" })
                if (const fs::path p = buscar(datos, n); !p.empty())
                    juego.mOficiales.push_back(p.filename().string());
            return true;
        }
        return false;
    }

    static std::vector<fs::path> carpetasBase(const std::string& raiz)
    {
        std::vector<fs::path> dirs{ raiz };
        for (const char* n : { "Morrowind", "openmw" })
            if (const fs::path sub = buscar(raiz, n); !sub.empty())
            {
                dirs.push_back(sub);
                if (const fs::path dentro = buscar(sub, "Morrowind"); !dentro.empty())
                    dirs.push_back(dentro);
            }
        return dirs;
    }

    Juego buscarJuego(const std::vector<std::string>& raices)
    {
        for (const std::string& raiz : raices)
            for (const fs::path& dir : carpetasBase(raiz))
            {
                Juego juego;
                if (probar(dir, juego))
                    return juego;
            }
        return {};
    }

    void Ajustes::cargar(const fs::path& archivo)
    {
        mLineas.clear();
        std::ifstream in(archivo);
        for (std::string l; std::getline(in, l);)
        {
            if (!l.empty() && l.back() == '\r')
                l.pop_back();
            mLineas.push_back(l);
        }
    }

    // Escribe al lado y renombra, para no dejar un archivo a medias si se corta la luz.
    static bool escribirSeguro(const fs::path& archivo, const std::string& texto)
    {
        const fs::path temporal = archivo.string() + ".tmp";
        {
            std::ofstream out(temporal, std::ios::binary | std::ios::trunc);
            out << texto;
            out.flush();
            if (!out)
                return false;
        }
        std::error_code ec;
        fs::rename(temporal, archivo, ec);
        if (!ec)
            return true;
        std::ofstream out(archivo, std::ios::binary | std::ios::trunc);
        out << texto;
        out.flush();
        return static_cast<bool>(out);
    }

    bool Ajustes::guardar(const fs::path& archivo) const
    {
        std::string t;
        for (const std::string& l : mLineas)
            t += l + "\n";
        return escribirSeguro(archivo, t);
    }

    static bool linea(const std::string& l, std::string& clave, std::string& valor)
    {
        const std::string s = recortar(l);
        const auto i = s.find('=');
        if (s.empty() || s[0] == '#' || s[0] == '[' || i == std::string::npos)
            return false;
        clave = recortar(s.substr(0, i));
        valor = recortar(s.substr(i + 1));
        return true;
    }

    std::string Ajustes::leer(const std::string& seccion, const std::string& clave, const std::string& defecto) const
    {
        std::string actual, k, v, r = defecto;
        for (const std::string& l : mLineas)
        {
            const std::string s = recortar(l);
            if (s.size() > 2 && s[0] == '[')
                actual = s.substr(1, s.find(']') - 1);
            else if (actual == seccion && linea(l, k, v) && k == clave)
                r = v;
        }
        return r;
    }

    void Ajustes::poner(const std::string& seccion, const std::string& clave, const std::string& valor)
    {
        std::string actual, k, v;
        std::size_t fin = std::string::npos;
        for (std::size_t i = 0; i < mLineas.size(); ++i)
        {
            const std::string s = recortar(mLineas[i]);
            if (s.size() > 2 && s[0] == '[')
                actual = s.substr(1, s.find(']') - 1);
            if (actual != seccion)
                continue;
            if (linea(mLineas[i], k, v) && k == clave)
            {
                mLineas[i] = clave + " = " + valor;
                return;
            }
            if (!s.empty())
                fin = i + 1;
        }
        if (fin == std::string::npos)
        {
            if (!mLineas.empty() && !recortar(mLineas.back()).empty())
                mLineas.emplace_back();
            mLineas.push_back("[" + seccion + "]");
            fin = mLineas.size();
        }
        mLineas.insert(mLineas.begin() + static_cast<std::ptrdiff_t>(fin), clave + " = " + valor);
    }

    void Estado::cargar(const fs::path& archivo)
    {
        std::ifstream in(archivo);
        for (std::string l; std::getline(in, l);)
        {
            const auto i = l.find('=');
            if (l.empty() || l[0] == '#' || i == std::string::npos)
                continue;
            const std::string k = recortar(l.substr(0, i)), v = recortar(l.substr(i + 1));
            const auto b = v.find('|');
            if (k == "mod" && b != std::string::npos)
                mOrden.emplace_back(v.substr(b + 1), v[0] == '1');
            else if (k == "plugin" && b != std::string::npos)
                mPlugins[minusculas(v.substr(b + 1))] = v[0] == '2' ? Uso::Pasto : v[0] == '1' ? Uso::Si : Uso::No;
            else
                mPropios[k] = v;
        }
    }

    bool Estado::guardar(const fs::path& archivo) const
    {
        std::ostringstream o;
        o << "# Lo escribe el lanzador. mod=activo|carpeta en orden de carga; plugin=0 no, 1 si, 2 pasto\n";
        for (const auto& [k, v] : mPropios)
            o << k << "=" << v << "\n";
        for (const auto& [ruta, activo] : mOrden)
            o << "mod=" << (activo ? 1 : 0) << "|" << ruta << "\n";
        for (const auto& [n, uso] : mPlugins)
            o << "plugin=" << static_cast<int>(uso) << "|" << n << "\n";
        return escribirSeguro(archivo, o.str());
    }

    std::string Estado::propio(const std::string& clave, const std::string& defecto) const
    {
        const auto it = mPropios.find(clave);
        return it == mPropios.end() ? defecto : it->second;
    }

    // Lee los maestros de la cabecera TES3.
    static std::vector<std::string> maestros(const fs::path& archivo)
    {
        std::vector<std::string> r;
        std::ifstream in(archivo, std::ios::binary);
        char h[16];
        if (!in.read(h, 16) || std::memcmp(h, "TES3", 4) != 0)
            return r;
        std::uint32_t largo;
        std::memcpy(&largo, h + 4, 4);
        if (largo > (1u << 20))
            return r;
        std::string d(largo, '\0');
        if (!in.read(d.data(), largo))
            return r;
        for (std::size_t i = 0; i + 8 <= d.size();)
        {
            std::uint32_t n;
            std::memcpy(&n, d.data() + i + 4, 4);
            if (n > d.size() - i - 8)
                break;
            if (d.compare(i, 4, "MAST") == 0)
                r.emplace_back(d.c_str() + i + 8, strnlen(d.data() + i + 8, n));
            i += 8 + n;
        }
        return r;
    }

    static bool leerCarpeta(const fs::path& dir, Mod& mod, std::vector<fs::path>& subcarpetas)
    {
        static const std::set<std::string> conocidas{ "meshes", "textures", "icons", "sound", "music", "splash", "bookart",
            "fonts", "video", "scripts", "l10n", "mygui", "shaders", "animations", "grass", "distantland", "openmw_aux" };
        static const std::set<std::string> inutiles{ "fomod", "docs", "doc", "readme", "documentation", "screenshots", "images",
            "source", "src", "tests", "test", "__macosx" };
        bool es = false;
        std::error_code ec;
        for (fs::directory_iterator it(dir, ec), fin; !ec && it != fin; it.increment(ec))
        {
            const fs::path& p = it->path();
            const std::string n = minusculas(p.filename().string());
            std::error_code e2;
            if (n.empty() || n[0] == '.')
                continue;
            if (it->is_directory(e2))
            {
                if (conocidas.contains(n))
                    es = true;
                else if (n == "mwse")
                    mod.mMwse = true;
                else if (!inutiles.contains(n))
                    subcarpetas.push_back(p);
                if (n == "shaders")
                {
                    std::error_code e3;
                    for (fs::directory_iterator s(p, e3), f; !e3 && s != f; s.increment(e3))
                        if (extension(s->path()) == ".omwfx")
                            mod.mEfectos.push_back(minusculas(s->path().stem().string()));
                }
            }
            else if (esPlugin(extension(p)))
            {
                es = true;
                Plugin plugin;
                plugin.mNombre = p.filename().string();
                plugin.mMaestros = maestros(p);
                mod.mScripts |= extension(p) == ".omwscripts";
                mod.mPlugins.push_back(std::move(plugin));
            }
            else if (extension(p) == ".bsa" || extension(p) == ".ba2")
            {
                es = true;
                mod.mBsa.push_back(p.filename().string());
            }
            else if (esArchivo(p))
                mod.mArchivos.push_back(p);
        }
        // Una carpeta que solo trae MWSE igual se muestra, para poder decir por que no sirve.
        if (mod.mMwse && !es && subcarpetas.empty())
            es = mod.mSoloMwse = true;
        const auto porNombre = [](const auto& a, const auto& b) { return minusculas(a) < minusculas(b); };
        std::sort(mod.mPlugins.begin(), mod.mPlugins.end(),
            [&](const Plugin& a, const Plugin& b) { return porNombre(a.mNombre, b.mNombre); });
        std::sort(mod.mBsa.begin(), mod.mBsa.end(), porNombre);
        std::sort(mod.mEfectos.begin(), mod.mEfectos.end());
        std::sort(subcarpetas.begin(), subcarpetas.end());
        return es;
    }

    static void agregarArchivos(const std::vector<fs::path>& archivos, std::vector<Mod>& mods)
    {
        for (const fs::path& a : archivos)
        {
            Mod mod;
            mod.mNombre = nombreLimpio(a.stem().string());
            mod.mRuta = mod.mArchivo = a;
            mods.push_back(std::move(mod));
        }
    }

    // Un mod puede traer varias carpetas opcionales ("00 Core", "01 Extras"): cada una es una entrada.
    static void recorrer(const fs::path& dir, const std::string& nombre, int nivel, std::vector<Mod>& mods)
    {
        Mod mod;
        std::vector<fs::path> sub;
        const bool es = leerCarpeta(dir, mod, sub);
        if (es)
        {
            mod.mNombre = nombre;
            mod.mRuta = dir;
            mods.push_back(std::move(mod));
        }
        else
            agregarArchivos(mod.mArchivos, mods);
        // Al lado de los archivos del mod tambien puede haber partes opcionales ("Optional", "01 Patch"...).
        if (nivel >= 3)
            return;
        for (const fs::path& p : sub)
        {
            const std::string n = p.filename().string();
            const std::string m = minusculas(n);
            // Una sola carpeta que envuelve todo ("Mod v1.2/...") no aporta nada al nombre.
            const bool envoltorio = sub.size() == 1 && !std::isdigit(static_cast<unsigned char>(n[0]));
            const bool igual = !es && (envoltorio || m == "data files" || m == "data" || m == minusculas(nombre));
            recorrer(p, igual ? nombre : nombre + " / " + n, nivel + 1, mods);
        }
    }

    static bool parecePasto(const std::string& nombre)
    {
        const std::string n = minusculas(nombre);
        return n.find("grass") != std::string::npos || n.find("groundcover") != std::string::npos;
    }

    // Los plugins de pasto solo definen modelos de la carpeta grass y los reparten por el mapa. Cargados como un plugin
    // comun hacen miles de objetos sueltos, asi que conviene reconocerlos aunque el nombre no lo diga.
    static bool esPasto(const fs::path& archivo)
    {
        if (parecePasto(archivo.filename().string()))
            return true;
        std::ifstream in(archivo, std::ios::binary);
        int pasto = 0;
        std::string d;
        for (int i = 0; i < 2000; ++i)
        {
            char h[16];
            std::uint32_t largo;
            if (!in.read(h, 16))
                break;
            std::memcpy(&largo, h + 4, 4);
            if (std::memcmp(h, "CELL", 4) == 0)
                break;
            const bool stat = std::memcmp(h, "STAT", 4) == 0;
            if ((!stat && std::memcmp(h, "TES3", 4) != 0) || largo > (1u << 20))
                return false;
            d.resize(largo);
            if (!in.read(d.data(), largo))
                return false;
            if (!stat)
                continue;
            const auto m = d.find("MODL");
            if (m == std::string::npos || m + 8 > d.size())
                return false;
            const std::string modelo = minusculas(d.substr(m + 8, 7));
            if (modelo.compare(0, 6, "grass\\") != 0 && modelo.compare(0, 6, "grass/") != 0)
                return false;
            ++pasto;
        }
        return pasto > 0;
    }

    // Plugins que estaban activos en la PC: [Game Files] de Morrowind.ini.
    static std::vector<std::string> activosEnPc(const fs::path& ini)
    {
        std::vector<std::string> r;
        std::ifstream in(ini);
        bool dentro = false;
        for (std::string l, k, v; std::getline(in, l);)
        {
            const std::string s = minusculas(recortar(l));
            if (!s.empty() && s[0] == '[')
                dentro = s == "[game files]";
            else if (dentro && linea(s, k, v) && k.compare(0, 8, "gamefile") == 0 && !esOficial(v))
                r.push_back(v);
        }
        return r;
    }

    std::vector<Mod> buscarMods(const std::vector<std::string>& raices, const Juego& juego, const Estado& estado)
    {
        std::vector<Mod> mods;
        std::vector<std::string> dePc;
        if (!juego.mDatos.empty())
        {
            Mod base;
            std::vector<fs::path> nada;
            leerCarpeta(juego.mDatos, base, nada);
            std::erase_if(base.mPlugins, [](const Plugin& p) { return esOficial(p.mNombre); });
            std::erase_if(base.mBsa, [](const std::string& b) {
                const std::string n = minusculas(b);
                return n == "morrowind.bsa" || n == "tribunal.bsa" || n == "bloodmoon.bsa";
            });
            base.mNombre = "Plugins dentro de Data Files";
            base.mRuta = juego.mDatos;
            base.mBase = true;
            if (!base.mPlugins.empty() || !base.mBsa.empty())
            {
                dePc = activosEnPc(juego.mIni);
                const auto lugarPc = [&](const Plugin& p) {
                    return std::find(dePc.begin(), dePc.end(), minusculas(p.mNombre)) - dePc.begin();
                };
                std::stable_sort(base.mPlugins.begin(), base.mPlugins.end(),
                    [&](const Plugin& a, const Plugin& b) { return lugarPc(a) < lugarPc(b); });
                mods.push_back(std::move(base));
            }
        }
        std::set<std::string> vistas, hechos;
        std::vector<fs::path> sueltos;
        for (const std::string& raiz : raices)
            for (const fs::path& dir : carpetasBase(raiz))
                if (const fs::path m = buscar(dir, "mods"); !m.empty() && vistas.insert(m.string()).second)
                {
                    std::error_code ec;
                    std::vector<fs::path> carpetas;
                    for (fs::directory_iterator it(m, ec), fin; !ec && it != fin; it.increment(ec))
                    {
                        std::error_code e2;
                        if (it->path().filename().string()[0] == '.')
                            continue;
                        if (it->is_directory(e2))
                        {
                            carpetas.push_back(it->path());
                            std::string firma;
                            if (std::ifstream f(it->path() / sMarcaArchivo); std::getline(f, firma))
                                hechos.insert(firma);
                        }
                        else if (esArchivo(it->path()))
                            sueltos.push_back(it->path());
                    }
                    std::sort(carpetas.begin(), carpetas.end(), [](const fs::path& a, const fs::path& b) {
                        return minusculas(a.filename().string()) < minusculas(b.filename().string());
                    });
                    for (const fs::path& c : carpetas)
                        recorrer(c, c.filename().string(), 0, mods);
                }
        std::sort(sueltos.begin(), sueltos.end());
        agregarArchivos(sueltos, mods);
        std::erase_if(mods, [&](const Mod& m) { return !m.mArchivo.empty() && hechos.contains(firmaArchivo(m.mArchivo)); });
        std::map<std::string, std::size_t> lugar;
        for (std::size_t i = 0; i < estado.mOrden.size(); ++i)
            lugar[estado.mOrden[i].first] = i;
        for (Mod& mod : mods)
        {
            const auto it = lugar.find(mod.mRuta.string());
            mod.mActivo = mod.mArchivo.empty() && it != lugar.end() && estado.mOrden[it->second].second;
            // La primera vez se respeta lo que estaba activo en la PC.
            const bool comoEnPc = mod.mBase && it == lugar.end() && !dePc.empty();
            if (comoEnPc)
                mod.mActivo = std::any_of(mod.mPlugins.begin(), mod.mPlugins.end(),
                    [&](const Plugin& p) { return std::find(dePc.begin(), dePc.end(), minusculas(p.mNombre)) != dePc.end(); });
            for (Plugin& p : mod.mPlugins)
            {
                const std::string n = minusculas(p.mNombre);
                const auto u = estado.mPlugins.find(n);
                p.mUso = comoEnPc && std::find(dePc.begin(), dePc.end(), n) == dePc.end() ? Uso::No
                    : u != estado.mPlugins.end()                                        ? u->second
                    : esPasto(mod.mRuta / p.mNombre)                                    ? Uso::Pasto
                                                                                        : Uso::Si;
            }
        }
        std::stable_sort(mods.begin(), mods.end(), [&](const Mod& a, const Mod& b) {
            const auto x = lugar.find(a.mRuta.string()), y = lugar.find(b.mRuta.string());
            const std::size_t i = x == lugar.end() ? SIZE_MAX : x->second, j = y == lugar.end() ? SIZE_MAX : y->second;
            return i < j;
        });
        revisarMaestros(mods, juego);
        return mods;
    }

    void revisarMaestros(std::vector<Mod>& mods, const Juego& juego)
    {
        for (Mod& m : mods)
            for (Plugin& p : m.mPlugins)
                p.mFalta.clear();
        // Se repite porque el que queda afuera tampoco le sirve de maestro a los demas.
        for (bool cambio = true; cambio;)
        {
            cambio = false;
            std::set<std::string> hay;
            for (const std::string& o : juego.mOficiales)
                hay.insert(minusculas(o));
            for (const Mod& m : mods)
                for (const Plugin& p : m.mPlugins)
                    if (m.mActivo && p.mUso != Uso::No && p.mFalta.empty())
                        hay.insert(minusculas(p.mNombre));
            for (Mod& m : mods)
                for (Plugin& p : m.mPlugins)
                    for (const std::string& x : p.mMaestros)
                        if (p.mFalta.empty() && !hay.contains(minusculas(x)))
                        {
                            p.mFalta = x;
                            cambio = true;
                        }
        }
    }

    void guardarMods(const std::vector<Mod>& mods, Estado& estado)
    {
        // Los que ahora no estan (un USB desconectado) se recuerdan al final.
        std::vector<std::pair<std::string, bool>> orden;
        std::set<std::string> puestos;
        for (const Mod& m : mods)
        {
            if (!m.mArchivo.empty())
                continue;
            orden.emplace_back(m.mRuta.string(), m.mActivo);
            puestos.insert(m.mRuta.string());
            for (const Plugin& p : m.mPlugins)
                estado.mPlugins[minusculas(p.mNombre)] = p.mUso;
        }
        for (const auto& o : estado.mOrden)
            if (!puestos.contains(o.first))
                orden.push_back(o);
        estado.mOrden = std::move(orden);
    }

    std::vector<std::string> ordenarPlugins(const std::vector<Mod>& mods, const Juego& juego, std::vector<std::string>& pasto)
    {
        std::vector<const Plugin*> lista;
        std::set<std::string> puestos;
        for (const bool esm : { true, false })
            for (const Mod& m : mods)
                for (const Plugin& p : m.mPlugins)
                {
                    const std::string e = extension(p.mNombre);
                    // Un plugin sin su maestro impide que el juego arranque: se deja afuera.
                    if (!m.mActivo || p.mUso == Uso::No || !p.mFalta.empty() || (e == ".esm" || e == ".omwgame") != esm)
                        continue;
                    if (!puestos.insert(minusculas(p.mNombre)).second)
                        continue;
                    if (p.mUso == Uso::Pasto)
                        pasto.push_back(p.mNombre);
                    else
                        lista.push_back(&p);
                }
        std::vector<std::string> salida = juego.mOficiales;
        std::set<std::string> listos, enCurso;
        for (const std::string& o : salida)
            listos.insert(minusculas(o));
        std::map<std::string, const Plugin*> porNombre;
        for (const Plugin* p : lista)
            porNombre[minusculas(p->mNombre)] = p;
        const std::function<void(const Plugin&)> poner = [&](const Plugin& p) {
            const std::string n = minusculas(p.mNombre);
            if (listos.contains(n) || !enCurso.insert(n).second)
                return;
            for (const std::string& m : p.mMaestros)
                if (const auto it = porNombre.find(minusculas(m)); it != porNombre.end())
                    poner(*it->second);
            listos.insert(n);
            salida.push_back(p.mNombre);
        };
        for (const Plugin* p : lista)
            poner(*p);
        return salida;
    }

    void escribirConfig(const fs::path& salida, const Juego& juego, const std::vector<Mod>& mods, const std::string& codificacion)
    {
        MwIniImporter importador;
        MwIniImporter::multistrmap cfg;
        importador.setInputEncoding(ToUTF8::calculateEncoding(codificacion));
        MwIniImporter::multistrmap ini = importador.loadIniFile(juego.mIni);
        for (const char* f : { "Fonts:Font 0", "Fonts:Font 1", "Fonts:Font 2" })
            ini.erase(f);
        importador.merge(cfg, ini);
        importador.mergeFallback(cfg, ini);
        for (const char* k : { "content", "fallback-archive", "data", "encoding" })
            cfg.erase(k);
        std::ostringstream t;
        t << "# Lo escribe el lanzador cada vez que se juega.\n";
        t << "encoding=" << codificacion << "\n";
        for (const char* n : { "Morrowind.bsa", "Tribunal.bsa", "Bloodmoon.bsa" })
            if (const fs::path b = buscar(juego.mDatos, n); !b.empty())
                t << "fallback-archive=" << b.filename().string() << "\n";
        // openmw.cfg escapa las comillas y el ampersand con '&'
        const auto ruta = [](const fs::path& p) {
            std::string r = "\"";
            for (const char c : p.string())
            {
                if (c == '"' || c == '&')
                    r += '&';
                r += c;
            }
            return r + "\"";
        };
        t << "data=" << ruta(juego.mDatos) << "\n";
        for (const Mod& m : mods)
            if (m.mActivo)
            {
                if (!m.mBase)
                    t << "data=" << ruta(m.mRuta) << "\n";
                for (const std::string& b : m.mBsa)
                    t << "fallback-archive=" << b << "\n";
            }
        std::vector<std::string> pasto;
        for (const std::string& p : ordenarPlugins(mods, juego, pasto))
            t << "content=" << p << "\n";
        for (const std::string& p : pasto)
            t << "groundcover=" << p << "\n";
        std::stringstream resto;
        importador.writeToFile(resto, cfg);
        t << resto.str();
        if (!escribirSeguro(salida, t.str()))
            throw std::runtime_error("no se pudo escribir " + salida.string());
    }
}
