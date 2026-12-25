// Autor: MXV9
#include "idioma.hpp"
#include "lanzador_archivo.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <vector>

#include <locale.h>
#include <sys/stat.h>

#include <archive.h>
#include <archive_entry.h>

namespace Lanzador
{
    namespace fs = std::filesystem;
    using Idioma::T;

    // "Mod.part01.rar" -> 1. Cero si no es un .rar partido.
    static int numeroDeParte(const fs::path& p)
    {
        std::string s = p.stem().string();
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        const auto i = s.rfind(".part");
        if (i == std::string::npos || i + 5 >= s.size() || s.size() - i - 5 > 4
            || s.find_first_not_of("0123456789", i + 5) != std::string::npos)
            return 0;
        return std::atoi(s.c_str() + i + 5);
    }

    // Todos los pedazos del archivo, en orden. Los que no estan partidos son uno solo.
    static std::vector<std::string> partes(const fs::path& p)
    {
        std::vector<std::string> r{ p.string() };
        if (numeroDeParte(p) != 1)
            return r;
        std::vector<std::pair<int, std::string>> otras;
        const auto base = [](const fs::path& x) {
            std::string s = x.stem().string();
            s.resize(s.size() - (s.size() - s.rfind('.')));
            return s;
        };
        std::error_code ec;
        for (fs::directory_iterator it(p.parent_path(), ec), fin; !ec && it != fin; it.increment(ec))
            if (const int n = numeroDeParte(it->path()); n > 1 && base(it->path()) == base(p))
                otras.emplace_back(n, it->path().string());
        std::sort(otras.begin(), otras.end());
        for (const auto& o : otras)
            r.push_back(o.second);
        return r;
    }

    // Falta un pedazo del medio, o el ultimo que hay avisa en su final que despues viene otro.
    static bool faltanPartes(const std::vector<std::string>& pedazos)
    {
        for (std::size_t i = 0; i < pedazos.size(); ++i)
            if (numeroDeParte(pedazos[i]) != static_cast<int>(i) + 1)
                return numeroDeParte(pedazos[0]) != 0;
        std::ifstream in(pedazos.back(), std::ios::binary | std::ios::ate);
        const std::streamoff largo = in.tellg();
        unsigned char f[32] = {};
        if (largo < 64 || !in.seekg(largo - 32) || !in.read(reinterpret_cast<char*>(f), sizeof(f)))
            return false;
        if (f[28] == 3 && f[29] == 5 && f[30] == 4) // RAR 5
            return (f[31] & 1) != 0;
        for (int n = 7; n <= 32; ++n) // RAR 4: tipo 0x7B, dos bytes de opciones y dos de largo
            if (const unsigned char* b = f + 32 - n; b[2] == 0x7B && b[5] == n && b[6] == 0)
                return (b[3] & 1) != 0;
        return false;
    }

    bool esArchivo(const fs::path& p)
    {
        if (numeroDeParte(p) > 1) // va junto con la primera parte
            return false;
        std::string e = p.extension().string();
        std::transform(e.begin(), e.end(), e.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return e == ".7z" || e == ".zip" || e == ".rar" || e == ".omwzip";
    }

    std::string nombreLimpio(const std::string& completo)
    {
        const std::string s = numeroDeParte(completo + ".rar") > 0 ? completo.substr(0, completo.rfind('.')) : completo;
        // Nexus agrega "-numero-version-fecha": la fecha tiene 9 o 10 cifras y es siempre lo ultimo.
        const auto ultimo = s.rfind('-');
        if (ultimo == std::string::npos || s.size() - ultimo - 1 < 9 || s.size() - ultimo - 1 > 10
            || s.find_first_not_of("0123456789", ultimo + 1) != std::string::npos)
            return s;
        // Hacia atras, hasta el numero de mod: el primer "-cifras-" desde el principio.
        for (std::size_t i = s.find('-'); i != std::string::npos && i < ultimo; i = s.find('-', i + 1))
        {
            const std::size_t fin = s.find('-', i + 1);
            if (fin != std::string::npos && fin - i - 1 >= 2 && s.find_first_not_of("0123456789", i + 1) == fin && i > 0)
            {
                std::string r = s.substr(0, i);
                while (!r.empty() && (r.back() == ' ' || r.back() == '.'))
                    r.pop_back();
                return r.empty() ? s : r;
            }
        }
        return s;
    }

    std::string firmaArchivo(const fs::path& p)
    {
        std::error_code e;
        const auto largo = fs::file_size(p, e);
        return p.filename().string() + "|" + (e ? std::string("0") : std::to_string(largo));
    }

    namespace
    {
        void agregarUtf8(std::string& r, unsigned c)
        {
            if (c < 0x80)
                r += static_cast<char>(c);
            else if (c < 0x800)
                (r += static_cast<char>(0xC0 | c >> 6)) += static_cast<char>(0x80 | (c & 63));
            else if (c < 0x10000)
                ((r += static_cast<char>(0xE0 | c >> 12)) += static_cast<char>(0x80 | (c >> 6 & 63)))
                    += static_cast<char>(0x80 | (c & 63));
            else
                (((r += static_cast<char>(0xF0 | c >> 18)) += static_cast<char>(0x80 | (c >> 12 & 63)))
                    += static_cast<char>(0x80 | (c >> 6 & 63)))
                    += static_cast<char>(0x80 | (c & 63));
        }

        bool esUtf8(const std::string& s)
        {
            for (std::size_t i = 0; i < s.size();)
            {
                const unsigned char c = static_cast<unsigned char>(s[i++]);
                int n = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : -1;
                if (n < 0)
                    return false;
                for (; n > 0; --n)
                    if (i >= s.size() || (static_cast<unsigned char>(s[i++]) & 0xC0) != 0x80)
                        return false;
            }
            return true;
        }

        // El nombre en UTF-8, venga como venga: 7z y rar guardan Unicode, los zip viejos la pagina de codigos de DOS.
        std::string nombreDe(archive_entry* e)
        {
            if (const char* u = archive_entry_pathname_utf8(e))
                if (esUtf8(u))
                    return u;
            std::string r;
            if (const wchar_t* w = archive_entry_pathname_w(e))
            {
                for (; *w; ++w)
                    agregarUtf8(r, static_cast<unsigned>(*w));
                return r;
            }
            const char* s = archive_entry_pathname(e);
            if (s == nullptr)
                return {};
            if (esUtf8(s))
                return s;
            static const unsigned dos[128] = { 0xC7, 0xFC, 0xE9, 0xE2, 0xE4, 0xE0, 0xE5, 0xE7, 0xEA, 0xEB, 0xE8, 0xEF, 0xEE, 0xEC,
                0xC4, 0xC5, 0xC9, 0xE6, 0xC6, 0xF4, 0xF6, 0xF2, 0xFB, 0xF9, 0xFF, 0xD6, 0xDC, 0xF8, 0xA3, 0xD8, 0xD7, 0x192, 0xE1,
                0xED, 0xF3, 0xFA, 0xF1, 0xD1, 0xAA, 0xBA, 0xBF };
            for (; *s; ++s)
            {
                const unsigned char c = static_cast<unsigned char>(*s);
                agregarUtf8(r, c < 0x80 ? c : dos[c - 0x80] ? dos[c - 0x80] : '_');
            }
            return r;
        }

        // Ruta relativa y sin sorpresas; vacia si hay que saltearla.
        std::string rutaSegura(std::string s)
        {
            std::replace(s.begin(), s.end(), '\\', '/');
            std::string r;
            for (std::size_t i = 0; i <= s.size();)
            {
                const std::size_t j = std::min(s.find('/', i), s.size());
                const std::string parte = s.substr(i, j - i);
                i = j + 1;
                if (parte.empty() || parte == ".")
                    continue;
                if (parte == ".." || (r.empty() && parte.size() == 2 && parte[1] == ':'))
                    return {};
                if (parte == "__MACOSX")
                    return {};
                r += (r.empty() ? "" : "/") + parte;
            }
            return r;
        }

        class Carpetas
        {
        public:
            bool crear(const std::string& ruta)
            {
                if (ruta.empty() || mHechas.contains(ruta))
                    return true;
                struct stat st;
                if (stat(ruta.c_str(), &st) != 0)
                {
                    const auto i = ruta.rfind('/');
                    if (i != std::string::npos && i > 0 && !crear(ruta.substr(0, i)))
                        return false;
                    if (mkdir(ruta.c_str(), 0777) != 0 && errno != EEXIST)
                        return false;
                }
                mHechas.insert(ruta);
                return true;
            }

        private:
            std::set<std::string> mHechas;
        };
    }

    Descompresor::~Descompresor()
    {
        mCancelar = true;
        esperar();
    }

    void Descompresor::esperar()
    {
        if (mHilo.joinable())
            mHilo.join();
    }

    void Descompresor::empezar(const fs::path& archivo, const fs::path& mods)
    {
        esperar();
        mArchivo = archivo;
        mMods = mods;
        mDestino.clear();
        mError.clear();
        mAvance = 0.f;
        mArchivos = 0;
        mCancelar = mTermino = false;
        mHilo = std::thread([this] {
            // libarchive pasa los nombres por el alfabeto del programa: sin esto pierde los que tienen acentos.
            if (const locale_t utf8 = newlocale(LC_CTYPE_MASK, "C.UTF-8", nullptr))
                uselocale(utf8);
            try
            {
                trabajar();
            }
            catch (const std::exception& e)
            {
                mError = e.what();
            }
            mTermino = true;
        });
    }

    void Descompresor::trabajar()
    {
        std::error_code ec;
        const std::string firma = firmaArchivo(mArchivo);
        const std::string entero = mArchivo.stem().string(), limpio = nombreLimpio(entero);
        fs::path final = mMods / limpio;
        if (fs::exists(final, ec))
            final = mMods / entero;
        for (int i = 2; fs::exists(final, ec); ++i)
            final = mMods / (entero + " " + std::to_string(i));
        // Se arma aparte y se le pone el nombre al final: si se corta la luz no queda un mod a medias.
        const fs::path parcial = mMods / ".descomprimiendo";
        fs::remove_all(parcial, ec);
        Carpetas carpetas;
        if (!carpetas.crear(parcial.string()))
        {
            mError = T("No se pudo crear la carpeta en {}", mMods.string());
            return;
        }

        const std::vector<std::string> pedazos = partes(mArchivo);
        std::vector<const char*> nombres;
        double total = 1.0;
        for (const std::string& p : pedazos)
        {
            nombres.push_back(p.c_str());
            if (const auto n = fs::file_size(p, ec); !ec)
                total += static_cast<double>(n);
        }
        nombres.push_back(nullptr);
        if (faltanPartes(pedazos))
        {
            fs::remove_all(parcial, ec);
            mError = T("Faltan partes del archivo. Copialas todas a la misma carpeta.");
            std::printf("[lanzador] %s: hay %zu partes y faltan mas\n", mArchivo.filename().string().c_str(), pedazos.size());
            return;
        }
        archive* a = archive_read_new();
        archive_read_support_format_zip(a);
        archive_read_support_format_7zip(a);
        archive_read_support_format_rar(a);
        archive_read_support_format_rar5(a);
        archive_read_support_filter_none(a);
        const auto mensaje = [&] {
            const char* m = archive_error_string(a);
            const std::string t = m ? m : "truncated";
            std::printf("[lanzador] %s: %s\n", mArchivo.filename().string().c_str(), t.c_str());
            if (t.find("ncrypt") != std::string::npos || t.find("assphrase") != std::string::npos)
                return T("El archivo tiene contraseña.");
            if (t.find("nrecognized") != std::string::npos)
                return T("No es un archivo .7z, .zip o .rar, o está dañado.");
            bool roto = false;
            for (const char* p : { "nsupported block", "header", "nvalid", "amaged", "orrupt", "rong", "ad " })
                roto = roto || t.find(p) != std::string::npos;
            if (roto || t.find("runcated") != std::string::npos || t.find("CRC") != std::string::npos || t.find("checksum") != std::string::npos)
                return T("El archivo está incompleto o dañado. Volvé a copiarlo.");
            return T("No se pudo abrir: {}", t);
        };
        std::vector<char> memoria(1 << 20);
        bool escribir = true;
        if (archive_read_open_filenames(a, nombres.data(), 1 << 18) != ARCHIVE_OK)
            mError = mensaje();
        while (mError.empty())
        {
            archive_entry* e = nullptr;
            const int r = archive_read_next_header(a, &e);
            if (r == ARCHIVE_EOF)
                break;
            if (r < ARCHIVE_WARN)
            {
                mError = mensaje();
                break;
            }
            const std::string ruta = rutaSegura(nombreDe(e));
            if (ruta.empty())
            {
                std::printf("[lanzador] archivo salteado: %s\n", nombreDe(e).c_str());
                continue;
            }
            const std::string completa = parcial.string() + "/" + ruta;
            if (archive_entry_filetype(e) == AE_IFDIR)
            {
                escribir = carpetas.crear(completa);
            }
            else if (archive_entry_filetype(e) == AE_IFREG)
            {
                if (archive_entry_is_encrypted(e))
                {
                    mError = T("El archivo tiene contraseña.");
                    break;
                }
                escribir = carpetas.crear(completa.substr(0, completa.rfind('/')));
                std::FILE* f = escribir ? std::fopen(completa.c_str(), "wb") : nullptr;
                escribir = f != nullptr;
                if (f)
                    std::setvbuf(f, nullptr, _IONBF, 0);
                la_int64_t leidos = 0;
                while (escribir)
                {
                    const auto n = archive_read_data(a, memoria.data(), memoria.size());
                    if (n < 0)
                    {
                        mError = mensaje();
                        break;
                    }
                    if (n == 0)
                        break;
                    escribir = std::fwrite(memoria.data(), 1, static_cast<std::size_t>(n), f) == static_cast<std::size_t>(n);
                    mAvance = std::max<float>(mAvance, static_cast<float>(static_cast<double>(archive_filter_bytes(a, -1)) / total));
                    leidos += n;
                    if (mCancelar)
                        break;
                }
                if (escribir && !mCancelar && mError.empty() && archive_entry_size_is_set(e) && leidos < archive_entry_size(e))
                    mError = T("El archivo está incompleto o dañado. Volvé a copiarlo.");
                if (f && std::fclose(f) != 0)
                    escribir = false;
                ++mArchivos;
            }
            if (!escribir && mError.empty())
                mError = errno == ENOSPC ? T("No queda lugar en el disco.") : T("No se pudo escribir {}.", ruta);
            if (mCancelar && mError.empty())
                mError = T("Cancelado.");
        }
        archive_read_free(a);
        if (mError.empty() && mArchivos == 0)
            mError = T("El archivo está vacío.");
        if (mError.empty())
        {
            std::ofstream(parcial / sMarcaArchivo) << firma << "\n";
            fs::rename(parcial, final, ec);
            if (ec)
                mError = T("No se pudo terminar: {}", ec.message());
            else
                mDestino = final;
        }
        if (!mError.empty())
            fs::remove_all(parcial, ec);
        std::printf("[lanzador] %s: %d archivos, %s\n", mArchivo.filename().string().c_str(), mArchivos.load(),
            mError.empty() ? final.string().c_str() : mError.c_str());
    }
}
