// Juego, mods y ajustes del lanzador de PS4 (sin graficos, para poder probarlo aparte). Autor: MXV9
#ifndef OPENMW_PS4_LANZADOR_DATOS_H
#define OPENMW_PS4_LANZADOR_DATOS_H
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace Lanzador
{
    namespace fs = std::filesystem;
    std::string minusculas(std::string s);
    fs::path buscar(const fs::path& dir, const std::string& nombre); // sin distinguir mayusculas

    struct Juego
    {
        fs::path mDatos;
        fs::path mIni;
        std::vector<std::string> mOficiales; // Morrowind.esm, Tribunal.esm...
        bool valido() const { return !mDatos.empty() && !mIni.empty(); }
    };
    Juego buscarJuego(const std::vector<std::string>& raices);

    enum class Uso
    {
        No,
        Si,
        Pasto
    };

    struct Plugin
    {
        std::string mNombre;
        std::vector<std::string> mMaestros;
        Uso mUso = Uso::Si;
        std::string mFalta; // maestro que no esta activo
    };

    struct Mod
    {
        std::string mNombre;
        fs::path mRuta; // carpeta que contiene meshes, textures, plugins...
        bool mActivo = false;
        bool mBase = false; // plugins sueltos dentro de Data Files
        std::vector<Plugin> mPlugins;
        std::vector<std::string> mBsa;
        std::vector<std::string> mEfectos; // shaders/*.omwfx
        std::vector<fs::path> mArchivos; // .7z, .zip o .rar encontrados en la carpeta
        fs::path mArchivo; // esta entrada es un mod todavia comprimido
        bool mMwse = false; // trae cosas para MWSE, que en OpenMW no existe
        bool mSoloMwse = false;
        bool mScripts = false; // trae .omwscripts
    };

    // settings.cfg: conserva comentarios, orden y lo que no conoce
    class Ajustes
    {
    public:
        void cargar(const fs::path& archivo);
        bool guardar(const fs::path& archivo) const;
        std::string leer(const std::string& seccion, const std::string& clave, const std::string& defecto) const;
        void poner(const std::string& seccion, const std::string& clave, const std::string& valor);

    private:
        std::vector<std::string> mLineas;
    };

    struct Estado
    {
        std::map<std::string, std::string> mPropios; // escala, hilos, codificacion
        std::vector<std::pair<std::string, bool>> mOrden; // ruta de cada mod y si esta activo
        std::map<std::string, Uso> mPlugins;
        void cargar(const fs::path& archivo);
        bool guardar(const fs::path& archivo) const;
        std::string propio(const std::string& clave, const std::string& defecto) const;
    };

    std::vector<Mod> buscarMods(const std::vector<std::string>& raices, const Juego& juego, const Estado& estado);
    void revisarMaestros(std::vector<Mod>& mods, const Juego& juego);
    void guardarMods(const std::vector<Mod>& mods, Estado& estado);
    // Orden final de carga: oficiales, .esm, resto; siempre despues de sus maestros.
    std::vector<std::string> ordenarPlugins(const std::vector<Mod>& mods, const Juego& juego, std::vector<std::string>& pasto);
    void escribirConfig(const fs::path& salida, const Juego& juego, const std::vector<Mod>& mods, const std::string& codificacion);
}
#endif
