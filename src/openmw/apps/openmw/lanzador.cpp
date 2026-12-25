// Pantalla de inicio de OpenMW en PS4: jugar, mods, graficos y juego, con el mando. Autor: MXV9
#include "lanzador.hpp"
#include "lanzador_opciones.hpp"
#include "lanzador_partidas.hpp"
#include "idioma.hpp"
#include "lanzador_archivo.hpp"
#include "lanzador_datos.hpp"

#include <SDL.h>
#include <SDL_opengles2.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <memory>
#include <thread>

#ifdef __PS4__
extern "C" int PS4_HuboCierre; // la vez anterior termino en un error
#else
static const int PS4_HuboCierre = 0;
#endif

#ifdef __PS4__
extern "C" int32_t sceSystemServiceParamGetInt(int32_t paramId, int32_t* value);
#endif

namespace Lanzador
{
    using Idioma::T;

    namespace
    {
        struct Letra
        {
            int c, x, y, w, h, dx, dy, avance;
        };
        struct Fuente
        {
            const Letra* letras;
            int cantidad, alto, espacio;
        };
#include "fuente.inc"

        struct Color
        {
            float r, g, b, a = 1.f;
        };
        constexpr Color cFondo{ .055f, .047f, .043f }, cPanel{ .098f, .082f, .071f }, cFila{ .165f, .133f, .106f },
            cTexto{ .91f, .86f, .76f }, cSuave{ .62f, .56f, .47f }, cOro{ .87f, .68f, .33f }, cAviso{ .93f, .47f, .33f },
            cVerde{ .60f, .74f, .42f };
        constexpr int W = 1920, H = 1080;

        // ---------------------------------------------------------------- dibujo
        class Dibujo
        {
        public:
            bool iniciar(const std::string& app)
            {
#define GL(n)                                                                                                          \
    if (!(n = reinterpret_cast<decltype(n)>(SDL_GL_GetProcAddress("gl" #n))))                                          \
        return fallo("falta gl" #n);
                GL(CreateShader) GL(ShaderSource) GL(CompileShader) GL(GetShaderiv) GL(GetShaderInfoLog) GL(CreateProgram)
                GL(AttachShader) GL(BindAttribLocation) GL(LinkProgram) GL(GetProgramiv) GL(UseProgram)
                GL(GetUniformLocation) GL(Uniform1i) GL(GenTextures) GL(BindTexture) GL(TexImage2D) GL(TexParameteri)
                GL(GenBuffers) GL(BindBuffer) GL(BufferData) GL(VertexAttribPointer) GL(EnableVertexAttribArray)
                GL(DisableVertexAttribArray) GL(DrawArrays) GL(Viewport) GL(ClearColor) GL(Clear) GL(Enable) GL(Disable)
                GL(BlendFunc) GL(ActiveTexture) GL(PixelStorei) GL(DeleteProgram) GL(DeleteShader) GL(DeleteTextures)
                GL(DeleteBuffers) GL(BindFramebuffer) GL(Finish)
#undef GL
                const char* v = "attribute vec4 p;attribute vec4 c;varying vec2 u;varying vec4 k;void main(){"
                                "gl_Position=vec4(p.x/960.0-1.0,1.0-p.y/540.0,0.0,1.0);u=p.zw;k=c;}";
                const char* f = "precision highp float;varying vec2 u;varying vec4 k;uniform sampler2D t;void main(){"
                                "gl_FragColor=vec4(k.rgb,k.a*texture2D(t,u).a);}";
                mPrograma = CreateProgram();
                for (int i = 0; i < 2; ++i)
                {
                    mShader[i] = CreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
                    ShaderSource(mShader[i], 1, i ? &f : &v, nullptr);
                    CompileShader(mShader[i]);
                    GLint ok = 0;
                    GetShaderiv(mShader[i], GL_COMPILE_STATUS, &ok);
                    if (!ok)
                    {
                        char log[400] = {};
                        GetShaderInfoLog(mShader[i], 399, nullptr, log);
                        return fallo(log);
                    }
                    AttachShader(mPrograma, mShader[i]);
                }
                BindAttribLocation(mPrograma, 0, "p");
                BindAttribLocation(mPrograma, 1, "c");
                LinkProgram(mPrograma);
                GLint ok = 0;
                GetProgramiv(mPrograma, GL_LINK_STATUS, &ok);
                if (!ok)
                    return fallo("no enlaza el shader");
                std::ifstream in(app + "/lanzador/fuente.bin", std::ios::binary);
                std::vector<char> atlas(1024 * 1024);
                if (!in.read(atlas.data(), static_cast<std::streamsize>(atlas.size())))
                    return fallo("falta fuente.bin");
                GenTextures(1, &mTextura);
                ActiveTexture(GL_TEXTURE0);
                BindTexture(GL_TEXTURE_2D, mTextura);
                PixelStorei(GL_UNPACK_ALIGNMENT, 1);
                TexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, 1024, 1024, 0, GL_ALPHA, GL_UNSIGNED_BYTE, atlas.data());
                PixelStorei(GL_UNPACK_ALIGNMENT, 4);
                for (const GLenum p : { GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER })
                    TexParameteri(GL_TEXTURE_2D, p, GL_LINEAR);
                for (const GLenum p : { GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T })
                    TexParameteri(GL_TEXTURE_2D, p, GL_CLAMP_TO_EDGE);
                GenBuffers(1, &mBuffer);
                return true;
            }

            void caja(float x, float y, float w, float h, Color c) { cuadro(x, y, w, h, 3.f, 3.f, 1.f, 1.f, c); }

            float ancho(const Fuente& f, const std::string& s, float escala = 1.f) const
            {
                float w = 0;
                for (std::size_t i = 0; i < s.size();)
                    w += avance(f, letra(s, i)) * escala;
                return w;
            }

            float texto(const Fuente& f, float x, float y, const std::string& s, Color c, float escala = 1.f)
            {
                for (std::size_t i = 0; i < s.size();)
                {
                    const int u = letra(s, i);
                    if (const Letra* l = hallar(f, u))
                        cuadro(x + l->dx * escala, y + l->dy * escala, l->w * escala, l->h * escala, l->x, l->y, l->w, l->h, c);
                    x += avance(f, u) * escala;
                }
                return x;
            }

            std::string recorte(const Fuente& f, std::string s, float maximo, float escala = 1.f) const
            {
                if (ancho(f, s, escala) <= maximo)
                    return s;
                while (!s.empty() && ancho(f, s + "…", escala) > maximo)
                {
                    while (!s.empty() && (s.back() & 0xC0) == 0x80)
                        s.pop_back();
                    if (!s.empty())
                        s.pop_back();
                }
                return s + "…";
            }

            // Parrafo con corte de linea; devuelve la altura final.
            float parrafo(const Fuente& f, float x, float y, float maximo, const std::string& s, Color c, float escala = 1.f)
            {
                std::string linea, palabra;
                const auto bajar = [&] {
                    texto(f, x, y, linea, c, escala);
                    y += f.alto * escala * 1.12f;
                    linea.clear();
                };
                for (std::size_t i = 0; i <= s.size(); ++i)
                {
                    if (i < s.size() && s[i] != ' ' && s[i] != '\n')
                    {
                        palabra += s[i];
                        continue;
                    }
                    if (!linea.empty() && ancho(f, linea + " " + palabra, escala) > maximo)
                        bajar();
                    while (linea.empty() && ancho(f, palabra, escala) > maximo) // una ruta larga, sin espacios
                    {
                        std::size_t n = palabra.size();
                        while (n > 1 && (ancho(f, palabra.substr(0, n), escala) > maximo || (n < palabra.size() && (palabra[n] & 0xC0) == 0x80)))
                            --n;
                        linea = palabra.substr(0, n);
                        palabra.erase(0, n);
                        bajar();
                    }
                    linea += (linea.empty() ? "" : " ") + palabra;
                    palabra.clear();
                    if (i == s.size() || s[i] == '\n')
                        bajar();
                }
                return y;
            }

            void empezar()
            {
                mVertices.clear();
                BindFramebuffer(GL_FRAMEBUFFER, 0);
                int w = W, h = H;
                SDL_GL_GetDrawableSize(mVentana, &w, &h);
                Viewport(0, 0, w, h);
                ClearColor(cFondo.r, cFondo.g, cFondo.b, 1.f);
                Clear(GL_COLOR_BUFFER_BIT);
            }

            void terminar()
            {
                UseProgram(mPrograma);
                Uniform1i(GetUniformLocation(mPrograma, "t"), 0);
                ActiveTexture(GL_TEXTURE0);
                BindTexture(GL_TEXTURE_2D, mTextura);
                Enable(GL_BLEND);
                BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                Disable(GL_DEPTH_TEST);
                BindBuffer(GL_ARRAY_BUFFER, mBuffer);
                BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(mVertices.size() * sizeof(float)), mVertices.data(),
                    GL_DYNAMIC_DRAW);
                for (GLuint i = 0; i < 2; ++i)
                {
                    EnableVertexAttribArray(i);
                    VertexAttribPointer(i, 4, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        reinterpret_cast<const void*>(static_cast<std::uintptr_t>(i * 4 * sizeof(float))));
                }
                DrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(mVertices.size() / 8));
                SDL_GL_SwapWindow(mVentana);
            }

            // El juego usa el mismo contexto: hay que dejarlo como nuevo.
            void cerrar()
            {
                for (GLuint i = 0; i < 2; ++i)
                {
                    DisableVertexAttribArray(i);
                    VertexAttribPointer(i, 4, GL_FLOAT, GL_FALSE, 0, nullptr);
                }
                BindBuffer(GL_ARRAY_BUFFER, 0);
                BindTexture(GL_TEXTURE_2D, 0);
                UseProgram(0);
                Disable(GL_BLEND);
                BlendFunc(GL_ONE, GL_ZERO);
                ClearColor(0, 0, 0, 0);
                DeleteBuffers(1, &mBuffer);
                DeleteTextures(1, &mTextura);
                DeleteProgram(mPrograma);
                DeleteShader(mShader[0]);
                DeleteShader(mShader[1]);
                Clear(GL_COLOR_BUFFER_BIT);
                SDL_GL_SwapWindow(mVentana);
                Finish();
            }

            SDL_Window* mVentana = nullptr;

        private:
            static bool fallo(const char* que)
            {
                std::printf("[lanzador] %s\n", que);
                return false;
            }

            static int letra(const std::string& s, std::size_t& i)
            {
                const unsigned char c = static_cast<unsigned char>(s[i++]);
                int n = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
                int u = n == 0 ? c : n == 1 ? c & 0x1F : n == 2 ? c & 0x0F : c & 0x07;
                for (; n > 0 && i < s.size(); --n)
                    u = (u << 6) | (static_cast<unsigned char>(s[i++]) & 0x3F);
                return u;
            }

            static const Letra* hallar(const Fuente& f, int c)
            {
                const Letra* fin = f.letras + f.cantidad;
                const Letra* l = std::find_if(f.letras, fin, [c](const Letra& x) { return x.c == c; });
                return l == fin ? nullptr : l;
            }

            static float avance(const Fuente& f, int c)
            {
                const Letra* l = hallar(f, c);
                return (l ? l->avance : f.espacio) / 64.f;
            }

            void cuadro(float x, float y, float w, float h, float u, float v, float uw, float vh, Color c)
            {
                const float a = u / 1024.f, b = v / 1024.f, d = (u + uw) / 1024.f, e = (v + vh) / 1024.f;
                const float p[6][4] = { { x, y, a, b }, { x + w, y, d, b }, { x, y + h, a, e }, { x + w, y, d, b },
                    { x + w, y + h, d, e }, { x, y + h, a, e } };
                for (const auto& q : p)
                    mVertices.insert(mVertices.end(), { q[0], q[1], q[2], q[3], c.r, c.g, c.b, c.a });
            }

            std::vector<float> mVertices;
            GLuint mPrograma = 0, mShader[2] = {}, mTextura = 0, mBuffer = 0;
#define GL(t, n) t n = nullptr;
            GL(PFNGLCREATESHADERPROC, CreateShader) GL(PFNGLSHADERSOURCEPROC, ShaderSource)
            GL(PFNGLCOMPILESHADERPROC, CompileShader) GL(PFNGLGETSHADERIVPROC, GetShaderiv)
            GL(PFNGLGETSHADERINFOLOGPROC, GetShaderInfoLog) GL(PFNGLCREATEPROGRAMPROC, CreateProgram)
            GL(PFNGLATTACHSHADERPROC, AttachShader) GL(PFNGLBINDATTRIBLOCATIONPROC, BindAttribLocation)
            GL(PFNGLLINKPROGRAMPROC, LinkProgram) GL(PFNGLGETPROGRAMIVPROC, GetProgramiv) GL(PFNGLUSEPROGRAMPROC, UseProgram)
            GL(PFNGLGETUNIFORMLOCATIONPROC, GetUniformLocation) GL(PFNGLUNIFORM1IPROC, Uniform1i)
            GL(PFNGLGENTEXTURESPROC, GenTextures) GL(PFNGLBINDTEXTUREPROC, BindTexture) GL(PFNGLTEXIMAGE2DPROC, TexImage2D)
            GL(PFNGLTEXPARAMETERIPROC, TexParameteri) GL(PFNGLGENBUFFERSPROC, GenBuffers) GL(PFNGLBINDBUFFERPROC, BindBuffer)
            GL(PFNGLBUFFERDATAPROC, BufferData) GL(PFNGLVERTEXATTRIBPOINTERPROC, VertexAttribPointer)
            GL(PFNGLENABLEVERTEXATTRIBARRAYPROC, EnableVertexAttribArray)
            GL(PFNGLDISABLEVERTEXATTRIBARRAYPROC, DisableVertexAttribArray) GL(PFNGLDRAWARRAYSPROC, DrawArrays)
            GL(PFNGLVIEWPORTPROC, Viewport) GL(PFNGLCLEARCOLORPROC, ClearColor) GL(PFNGLCLEARPROC, Clear)
            GL(PFNGLENABLEPROC, Enable) GL(PFNGLDISABLEPROC, Disable) GL(PFNGLBLENDFUNCPROC, BlendFunc)
            GL(PFNGLACTIVETEXTUREPROC, ActiveTexture) GL(PFNGLPIXELSTOREIPROC, PixelStorei)
            GL(PFNGLDELETEPROGRAMPROC, DeleteProgram) GL(PFNGLDELETESHADERPROC, DeleteShader)
            GL(PFNGLDELETETEXTURESPROC, DeleteTextures) GL(PFNGLDELETEBUFFERSPROC, DeleteBuffers)
            GL(PFNGLBINDFRAMEBUFFERPROC, BindFramebuffer) GL(PFNGLFINISHPROC, Finish)
#undef GL
        };

        // ---------------------------------------------------------------- opciones
#define SINO                                                                                                           \
    {                                                                                                                  \
        { "No", "false" }, { "Sí", "true" }                                                                            \
    }

        const std::vector<Opcion>& juego()
        {
            static const std::vector<Opcion> o{
                { "Tamaño de los menús", "", { { "GUI", "scaling factor" } },
                    { { "100 %", "1.0" }, { "125 %", "1.25" }, { "150 %", "1.5" }, { "175 %", "1.75" }, { "200 %", "2.0" } }, 2 },
                { "Tamaño de la letra", "", { { "GUI", "font size" } }, { { "14", "14" }, { "16", "16" }, { "18", "18" }, { "20", "20" } }, 1 },
                { "Menús para mando", "Menús pensados para el mando. En No quedan las ventanas de PC con un puntero.",
                    { { "GUI", "controller menus" } }, SINO, 1 },
                { "Idioma de los menús", "Los diálogos, misiones y objetos salen en el idioma de tu copia de Morrowind.",
                    { { "General", "preferred locales" }, { "General", "gmst overrides l10n" } },
                    { { "Español", "es,en|false" }, { "Inglés", "en|true" }, { "Francés", "fr,en|false" }, { "Alemán", "de,en|false" },
                        { "Polaco", "pl,en|false" }, { "Ruso", "ru,en|false" }, { "Sueco", "sv,en|false" } }, 0 },
                { "Alfabeto de tu copia", "Tiene que coincidir con tu copia del juego, o los acentos salen mal.", { { "", "codificacion" } },
                    { { "Español, inglés, francés…", "win1252" }, { "Polaco, checo, húngaro", "win1250" }, { "Ruso", "win1251" } }, 0 },
                { "Subtítulos", "", { { "GUI", "subtitles" } }, SINO, 1 },
                { "Vibración", "El mando vibra cuando pierdes salud.", { { "", "vibracion" } }, { { "No", "0" }, { "Sí", "1" } }, 1 },
                { "Luz del mando", "Va de verde a rojo según tu salud.", { { "", "luz" } }, { { "No", "0" }, { "Sí", "1" } }, 1 },
                { "Sensibilidad de la cámara", "", { { "Input", "camera sensitivity" } },
                    { { "50 %", "0.5" }, { "75 %", "0.75" }, { "100 %", "1.0" }, { "150 %", "1.5" }, { "200 %", "2.0" } }, 2 },
                { "Invertir cámara vertical", "", { { "Input", "invert y axis" } }, SINO, 0 },
                { "Guardado automático", "Guarda al descansar.", { { "Saves", "autosave" } }, SINO, 1 },
                { "Guardados rápidos", "Cuántos se conservan.", { { "Saves", "max quicksaves" } }, { { "1", "1" }, { "3", "3" }, { "5", "5" }, { "10", "10" } }, 0 },
                { "Marcar objetos ajenos", "Avisa cuando algo tiene dueño.", { { "Game", "show owned" } },
                    { { "No", "0" }, { "En el nombre", "1" }, { "En la mira", "2" }, { "En los dos", "3" } }, 0 },
                { "Mostrar daño de proyectiles", "", { { "Game", "show projectile damage" } }, SINO, 0 },
                { "Mostrar datos de armas", "Alcance y velocidad.", { { "Game", "show melee info" } }, SINO, 0 },
                { "Mostrar probabilidad de encantar", "", { { "Game", "show enchant chance" } }, SINO, 0 },
                { "Mostrar duración de efectos", "", { { "Game", "show effect duration" } }, SINO, 0 },
                { "Temas en color", "Colorea los temas de conversación nuevos y los agotados.", { { "GUI", "color topic enable" } }, SINO, 0 },
                { "Mejor ataque automático", "Usa siempre el ataque más fuerte del arma.", { { "Game", "best attack" } }, SINO, 0 },
                { "Movimiento suave", "Los personajes giran y arrancan de a poco.", { { "Game", "smooth movement" } }, SINO, 0 },
                { "Transiciones de animación", "Suaviza el cambio entre animaciones.", { { "Game", "smooth animation transitions" } }, SINO, 0 },
                { "Girar hacia donde se camina", "", { { "Game", "turn to movement direction" } }, SINO, 0 },
                { "Animaciones de mods", "Carga las animaciones extra que traen algunos mods.", { { "Game", "use additional anim sources" } }, SINO, 0 },
                { "Armas en la funda", "Necesita un mod con esos modelos y Animaciones de mods en Sí.", { { "Game", "weapon sheathing" } }, SINO, 0 },
                { "Escudo en la espalda", "Necesita un mod con esos modelos y Animaciones de mods en Sí.", { { "Game", "shield sheathing" } }, SINO, 0 },
            };
            return o;
        }

        // ---------------------------------------------------------------- pantalla
        enum Boton
        {
            Nada,
            Arriba,
            Abajo,
            Izquierda,
            Derecha,
            Cruz,
            Circulo,
            Cuadrado,
            Triangulo,
            L1,
            R1,
            L2,
            R2,
            Opciones
        };

        class Pantalla
        {
        public:
            Pantalla(const Rutas& rutas, Dibujo& d)
                : mRutas(rutas)
                , d(d)
            {
                mAjustes.cargar(rutas.mBase + "/config/settings.cfg");
                mFabrica.cargar(rutas.mApp + "/settings.cfg");
                mEstado.cargar(rutas.mBase + "/config/lanzador.cfg");
                leerIdioma();
                actualizar();
                // Lo que se ve en pantalla es lo que se usa: los valores de fabrica tambien quedan escritos.
                for (const auto* lista : { &graficos(), &juego() })
                    for (const Opcion& o : *lista)
                        if (std::all_of(o.claves.begin(), o.claves.end(), [this](const Clave& c) { return leer(c).empty(); }))
                            elegir(o, o.defecto);
                revisar();
                leerUltimoError();
            }

            // ------------------------------------------------------------ idioma
            void leerIdioma()
            {
                const std::string i = mEstado.propio("idioma", "");
                mSinIdioma = i.empty();
                Idioma::ingles() = mSinIdioma ? !consolaEnEspanol() : i == "en";
            }

            // Cambia el lanzador y tambien los menus del juego, salvo que se haya elegido a mano otro idioma para ellos.
            void ponerIdioma(bool ingles)
            {
                Idioma::ingles() = ingles;
                mEstado.mPropios["idioma"] = ingles ? "en" : "es";
                for (const Opcion& o : juego())
                    if (std::strcmp(o.nombre, "Idioma de los menús") == 0 && elegido(o) <= 1)
                        elegir(o, ingles ? 1 : 0);
                guardarTodo();
            }

            static bool consolaEnEspanol()
            {
#ifdef __PS4__
                std::int32_t v = -1;
                return sceSystemServiceParamGetInt(1, &v) == 0 && (v == 3 || v == 20); // España y Latinoamerica
#else
                return true;
#endif
            }

            void dibujarIdioma()
            {
                d.texto(F_titulo, 90, 250, "OpenMW", cOro);
                d.texto(F_texto, 90, 350, "Choose your language", cTexto);
                d.texto(F_texto, 90, 396, "Elegí tu idioma", cTexto);
                static const char* const botones[] = { "English", "Español" };
                for (int i = 0; i < 2; ++i)
                {
                    const bool sel = Idioma::ingles() == (i == 0);
                    d.caja(90 + i * 420, 490, 380, 90, sel ? cOro : cFila);
                    d.texto(F_texto, 90 + i * 420 + (380 - d.ancho(F_texto, botones[i])) / 2, 516, botones[i], sel ? cFondo : cTexto);
                }
                d.texto(F_texto, 90, 640, Idioma::ingles() ? "You can change it later on the first tab." : "Podés cambiarlo después en la primera pestaña.", cSuave, .9f);
                d.caja(0, H - 84, W, 84, cPanel);
                d.texto(F_texto, 90, H - 62, Idioma::ingles() ? "◀▶ Choose     ✕ Continue" : "◀▶ Elegir     ✕ Seguir", cSuave, .9f);
            }

            // Si la vez anterior el juego no pudo empezar, explicar por que y, si se puede, que mod fue.
            void leerUltimoError()
            {
                const std::string archivo = mRutas.mBase + "/config/ultimo-error";
                {
                    std::ifstream in(archivo);
                    for (std::string l; std::getline(in, l) && mUltimoError.size() < 500;)
                        mUltimoError += (mUltimoError.empty() ? "" : " ") + l;
                }
                std::error_code e;
                fs::remove(archivo, e);
                if (mUltimoError.empty())
                    return;
                const std::string m = minusculas(mUltimoError);
                for (const Mod& mod : mMods)
                    for (const Plugin& p : mod.mPlugins)
                        if (mod.mActivo && p.mUso != Uso::No && m.find(minusculas(p.mNombre)) != std::string::npos)
                            mCulpable = mod.mNombre;
            }

            // Quien viene de una version anterior recibe los valores nuevos solo en lo que cambio.
            void actualizar()
            {
                if (std::atoi(mEstado.propio("version", "0").c_str()) < 5)
                {
                    const std::string idioma = mAjustes.leer("General", "preferred locales", "");
                    for (const Opcion& o : juego())
                        if (std::strcmp(o.nombre, "Idioma de los menús") == 0 && (idioma.empty() || idioma == "en"))
                            elegir(o, o.defecto);
                }
                if (std::atoi(mEstado.propio("version", "0").c_str()) < 4)
                {
                    for (const Opcion& o : graficos())
                        if (std::strcmp(o.nombre, "Mundo optimizado") == 0 || std::strcmp(o.nombre, "Dibujar en otro hilo") == 0)
                            elegir(o, o.defecto);
                }
                mEstado.mPropios["version"] = "5";
                std::error_code e;
                // La marca cuenta los arranques seguidos que no llegaron a mostrar el juego.
                int intentos = -1;
                if (std::ifstream f(sMarcaHilos); f)
                    f >> intentos;
                if (intentos >= 0 && (PS4_HuboCierre || intentos >= 2))
                {
                    mEstado.mPropios["hilos"] = "false";
                    mMensaje = T("La última vez falló al empezar: apagué \"Dibujar en otro hilo\".");
                    fs::remove(sMarcaHilos, e);
                }
            }

            void revisar()
            {
                mJuego = buscarJuego(mRutas.mRaices);
                mMods = buscarMods(mRutas.mRaices, mJuego, mEstado);
                armarEfectos();
            }

            // true cuando hay que jugar
            bool tocar(Boton b)
            {
                mMensaje.clear();
                if (mSinIdioma)
                {
                    if (b >= Arriba && b <= Derecha)
                        Idioma::ingles() = !Idioma::ingles();
                    if (b == Cruz || b == Opciones)
                    {
                        ponerIdioma(Idioma::ingles());
                        mSinIdioma = false;
                    }
                    return false;
                }
                if (mDescompresor.activo() && b == Circulo && mMoviendo < 0)
                {
                    mCola.clear();
                    mDescompresor.cancelar();
                    return false;
                }
                if (b == L1 || b == R1)
                {
                    mMoviendo = -1;
                    mPagina = (mPagina + (b == R1 ? 1 : 3)) % 4;
                    mFila = 0;
                    if (mPagina == 1 && !mCulpable.empty())
                        for (int i = 0; i < static_cast<int>(mMods.size()); ++i)
                            if (mMods[i].mNombre == mCulpable)
                                irA(i);
                    return false;
                }
                if (b == Opciones || (mPagina == 0 && b == Cruz && mFila == 0))
                    return jugar();
                if (mPagina == 0)
                {
                    // dos columnas: jugar, buscar, idioma | copiar partidas, traer partidas
                    if (b == Arriba || b == Abajo)
                        mFila = mFila < 3 ? (mFila + (b == Abajo ? 1 : 2)) % 3 : 7 - mFila;
                    if (b == Izquierda || b == Derecha)
                        mFila = mFila >= 3 ? mFila - 3 : mFila == 0 ? 3 : 4;
                    if (mFila == 2 && b == Cruz)
                        ponerIdioma(!Idioma::ingles());
                    if (mFila >= 3 && b == Cruz && !mCopia.activo())
                        mTrayendo = mFila == 4, mCopia.empezar({ mRutas.mRaices.begin() + 1, mRutas.mRaices.end() }, mRutas.mBase + "/userdata/saves", mFila == 4);
                    if (b == Cruz && mFila == 1)
                    {
                        guardarTodo();
                        revisar();
                        mMensaje = T(mJuego.valido() ? "Listo." : "Sigue sin aparecer.");
                    }
                    return false;
                }
                if (mPagina == 1)
                    tocarMods(b);
                else
                    tocarOpciones(b);
                return false;
            }

            void dibujar()
            {
                seguirDescomprimiendo();
                if (mCopia.activo() && mCopia.termino())
                    mMensaje = mCopia.esperar();
                d.empezar();
                if (mSinIdioma)
                {
                    dibujarIdioma();
                    d.terminar();
                    return;
                }
                d.caja(0, 0, W, 132, cPanel);
                d.texto(F_titulo, 90, 36, "OpenMW", cOro);
                static const char* const paginas[] = { "Jugar", "Mods", "Gráficos", "Juego" };
                float x = 520;
                d.texto(F_texto, x - 62, 48, "L1", cSuave, .8f);
                for (int i = 0; i < 4; ++i)
                {
                    const float w = d.ancho(F_texto, T(paginas[i]));
                    d.texto(F_texto, x, 44, T(paginas[i]), i == mPagina ? cTexto : cSuave);
                    if (i == mPagina)
                        d.caja(x, 128, w, 4, cOro);
                    x += w + 64;
                }
                d.texto(F_texto, x - 30, 48, "R1", cSuave, .8f);
                if (mPagina == 1 && !mMods.empty())
                {
                    const std::string p = T("Lista {}", std::to_string(perfil()));
                    const float w = d.ancho(F_texto, p);
                    d.texto(F_texto, W - 90 - 62 - w, 44, p, cOro);
                    d.texto(F_texto, W - 90 - 62 - w - 62, 48, "L2", cSuave, .8f);
                    d.texto(F_texto, W - 90 - 40, 48, "R2", cSuave, .8f);
                }
                if (mPagina == 0)
                    dibujarInicio();
                else if (mPagina == 1)
                    dibujarMods();
                else
                    dibujarOpciones();
                d.caja(0, H - 84, W, 84, cPanel);
                const float derecha = mMensaje.empty() ? W : W - 90 - d.ancho(F_texto, mMensaje, .9f);
                if (90 + d.ancho(F_texto, pie(), .9f) + 40 < derecha)
                    d.texto(F_texto, 90, H - 62, pie(), cSuave, .9f);
                d.texto(F_texto, std::max(90.f, derecha), H - 62, mMensaje, cAviso, .9f);
                d.terminar();
            }

            const Estado& estado() const { return mEstado; }

        private:
            struct FilaMod
            {
                int mod, plugin; // plugin -1: la fila es el mod
            };

            std::vector<FilaMod> filasMods() const
            {
                std::vector<FilaMod> f;
                for (int i = 0; i < static_cast<int>(mMods.size()); ++i)
                {
                    f.push_back({ i, -1 });
                    if (mMods[i].mActivo && mMoviendo < 0)
                        for (int j = 0; j < static_cast<int>(mMods[i].mPlugins.size()); ++j)
                            f.push_back({ i, j });
                }
                return f;
            }

            std::string pie() const { return T(pieEs()); }

            const char* pieEs() const
            {
                if (mPagina == 0)
                    return "✕ Elegir";
                if (mPagina == 1)
                {
                    if (mMods.empty())
                        return "✕ Buscar de nuevo     OPTIONS Jugar";
                    if (mDescompresor.activo())
                        return "○ Cancelar";
                    const auto filas = filasMods();
                    if (mMoviendo < 0 && mFila < static_cast<int>(filas.size()) && !mMods[filas[mFila].mod].mArchivo.empty())
                        return "✕ Descomprimir     △ Buscar de nuevo     OPTIONS Jugar";
                    return mMoviendo >= 0 ? "▲▼ Mover     □ Dejar acá" : "✕ Activar     ◀▶ Uso del plugin     □ Cambiar orden     △ Buscar de nuevo     OPTIONS Jugar";
                }
                return "◀▶ Cambiar     △ Valor de fábrica     OPTIONS Jugar";
            }

            // ------------------------------------------------------------ inicio
            void dibujarInicio()
            {
                float y = 210;
                d.texto(F_titulo, 90, y, T(mJuego.valido() ? "Morrowind está listo" : "Falta Morrowind"), cTexto);
                y += 90;
                if (mJuego.valido())
                {
                    std::string que;
                    for (const std::string& o : mJuego.mOficiales)
                        que += (que.empty() ? "" : ", ") + o.substr(0, o.find('.'));
                    y = d.parrafo(F_texto, 90, y, 1700, que, cSuave);
                    y = d.parrafo(F_texto, 90, y, 1700, mJuego.mDatos.string(), cSuave);
                    const auto n = std::count_if(mMods.begin(), mMods.end(), [](const Mod& m) { return m.mActivo; });
                    y = d.parrafo(F_texto, 90, y, 1700,
                        n == 0 ? T("Sin mods activos") : n == 1 ? T("1 mod activo") : T("{} mods activos", std::to_string(n)), cSuave);
                    const auto c = std::count_if(mMods.begin(), mMods.end(), [](const Mod& m) { return !m.mArchivo.empty(); });
                    if (c > 0)
                        y = d.parrafo(F_texto, 90, y, 1700,
                            c == 1 ? T("Hay 1 mod comprimido: abrilo en la pestaña Mods") : T("Hay {} mods comprimidos: abrilos en la pestaña Mods", std::to_string(c)), cOro);
                    if (!mUltimoError.empty())
                    {
                        y = d.parrafo(F_texto, 90, y + 24, 1700, T("La última vez no pudo empezar: {}", mUltimoError), cAviso, .9f);
                        if (!mCulpable.empty())
                            y = d.parrafo(F_texto, 90, y, 1700, T("Parece ser por el mod {}. Probá apagarlo en la pestaña Mods.", mCulpable), cAviso, .9f);
                    }
                }
                else
                    y = d.parrafo(F_texto, 90, y, 1500,
                        T(mJuego.mDatos.empty()
                            ? "Copiá la carpeta entera del juego de PC a /data/openmw/Morrowind, o a un USB en una carpeta llamada Morrowind."
                            : "Encontré Data Files, pero falta Morrowind.ini. Está en la carpeta principal del juego: copiala entera."),
                        cSuave);
                y += 60;
                static const char* const botones[] = { "Jugar", "Buscar de nuevo", "" };
                for (int i = 0; i < 3; ++i, y += 92)
                {
                    const bool sel = mFila == i, puede = i > 0 || mJuego.valido();
                    d.caja(90, y, i == 2 ? 620 : 480, 76, sel ? cOro : cFila);
                    if (i < 2)
                    {
                        const bool este = mFila == 3 + i, ahora = mCopia.activo() && mTrayendo == (i == 1);
                        d.caja(760, y, 700, 76, este ? cOro : cFila);
                        d.texto(F_texto, 792, y + 19, T(ahora ? "Copiando…" : i == 0 ? "Copiar partidas a un USB" : "Traer partidas de un USB"), este ? cFondo : cTexto);
                    }
                    d.texto(F_texto, 122, y + 19, i == 2 ? "Idioma / Language: " + std::string(Idioma::ingles() ? "English" : "Español") : T(botones[i]), !puede ? cSuave : sel ? cFondo : cTexto);
                }
                d.texto(F_texto, 90, y + 40, T("En el juego, apretá el touchpad para cambiar los gráficos."), cSuave, .9f);
            }

            bool jugar()
            {
                if (!mJuego.valido())
                {
                    mPagina = 0;
                    mMensaje = T("Primero hay que copiar Morrowind.");
                    return false;
                }
                if (mDescompresor.activo())
                {
                    mMensaje = T("Esperá a que termine de descomprimir.");
                    return false;
                }
                if (mCopia.activo())
                {
                    mMensaje = T("Esperá a que termine de copiar.");
                    return false;
                }
                std::string error;
                if (!guardarTodo() || !escribir(error))
                {
                    mMensaje = error.empty() ? T("No se pudo guardar en /data/openmw.") : error;
                    return false;
                }
                return true;
            }

        public:
            bool escribir(std::string& error)
            {
                try
                {
                    escribirConfig(mRutas.mBase + "/auto/openmw.cfg", mJuego, mMods, mEstado.propio("codificacion", "win1252"));
                    return true;
                }
                catch (const std::exception& e)
                {
                    error = e.what();
                    return false;
                }
            }

            bool guardarTodo()
            {
                guardarMods(mMods, mEstado);
                bool pasto = false;
                for (const Mod& m : mMods)
                    for (const Plugin& p : m.mPlugins)
                        pasto |= m.mActivo && p.mUso == Uso::Pasto && p.mFalta.empty();
                mAjustes.poner("Groundcover", "enabled", pasto ? "true" : "false");
                const bool a = mAjustes.guardar(mRutas.mBase + "/config/settings.cfg");
                const bool b = mEstado.guardar(mRutas.mBase + "/config/lanzador.cfg");
                return a && b;
            }

            const Juego& elJuego() const { return mJuego; }

        private:
            // ------------------------------------------------------------ mods
            void tocarMods(Boton b)
            {
                if (mDescompresor.activo() && (b == Triangulo || b == L2 || b == R2))
                    return;
                if (b == L2 || b == R2)
                {
                    cambiarPerfil(b == R2 ? 1 : 3);
                    return;
                }
                if (b == Triangulo || (mMods.empty() && b == Cruz))
                {
                    guardarTodo();
                    revisar();
                    mFila = 0;
                    return;
                }
                const auto filas = filasMods();
                if (filas.empty())
                    return;
                mFila = std::min<int>(mFila, static_cast<int>(filas.size()) - 1);
                const FilaMod f = filas[mFila];
                if (mMoviendo >= 0)
                {
                    const int destino = mMoviendo + (b == Abajo ? 1 : b == Arriba ? -1 : 0);
                    if (destino != mMoviendo && destino >= 0 && destino < static_cast<int>(mMods.size())
                        && mMods[destino].mArchivo.empty())
                    {
                        std::swap(mMods[mMoviendo], mMods[destino]);
                        mMoviendo = mFila = destino;
                    }
                    if (b == Cuadrado || b == Cruz || b == Circulo)
                    {
                        const int cual = mMoviendo;
                        mMoviendo = -1;
                        irA(cual);
                    }
                    return;
                }
                if (b == Arriba || b == Abajo)
                    mFila = (mFila + (b == Abajo ? 1 : static_cast<int>(filas.size()) - 1)) % static_cast<int>(filas.size());
                else if (!mMods[f.mod].mArchivo.empty())
                {
                    if (b != Cruz)
                        return;
                    const fs::path a = mMods[f.mod].mArchivo;
                    if (!enCola(a))
                        mCola.push_back(a);
                    seguirDescomprimiendo();
                }
                else if (b == Cuadrado)
                    mMoviendo = mFila = f.mod;
                else if (b == Cruz || b == Izquierda || b == Derecha)
                {
                    Mod& m = mMods[f.mod];
                    if (f.plugin < 0 && m.mSoloMwse && !m.mActivo)
                        mMensaje = T("Este mod necesita MWSE, que en OpenMW no existe.");
                    else if (f.plugin < 0)
                        m.mActivo = !m.mActivo;
                    else
                    {
                        Uso& u = m.mPlugins[f.plugin].mUso;
                        if (b == Cruz)
                            u = u == Uso::No ? Uso::Si : Uso::No;
                        else
                            u = static_cast<Uso>((static_cast<int>(u) + (b == Izquierda ? 2 : 1)) % 3);
                    }
                    revisarMaestros(mMods, mJuego);
                    armarEfectos();
                }
            }

            // Cuatro listas de mods: cada una recuerda cuales estan activos, su orden y el uso de cada plugin.
            int perfil() const { return std::clamp(std::atoi(mEstado.propio("perfil", "1").c_str()), 1, 4); }

            void cambiarPerfil(int d)
            {
                const auto archivo = [this](int p) { return mRutas.mBase + "/config/mods-" + std::to_string(p) + ".cfg"; };
                mMoviendo = -1;
                guardarMods(mMods, mEstado);
                Estado este, otro;
                este.mOrden = mEstado.mOrden;
                este.mPlugins = mEstado.mPlugins;
                if (!este.guardar(archivo(perfil())))
                {
                    mMensaje = T("No se pudo guardar en /data/openmw.");
                    return;
                }
                const int nuevo = (perfil() - 1 + d) % 4 + 1;
                std::error_code e;
                if (fs::exists(archivo(nuevo), e)) // la primera vez arranca igual a la lista de la que viene
                {
                    otro.cargar(archivo(nuevo));
                    mEstado.mOrden = otro.mOrden;
                    mEstado.mPlugins = otro.mPlugins;
                }
                mEstado.mPropios["perfil"] = std::to_string(nuevo);
                revisar();
                guardarTodo();
                mFila = mTope = 0;
                const auto n = std::count_if(mMods.begin(), mMods.end(), [](const Mod& m) { return m.mActivo; });
                mMensaje = n == 0 ? T("Sin mods activos") : n == 1 ? T("1 mod activo") : T("{} mods activos", std::to_string(n));
            }

            // ---------------------------------------------------- mods comprimidos
            bool enCola(const fs::path& a) const { return std::find(mCola.begin(), mCola.end(), a) != mCola.end(); }

            // Se llama en cada cuadro: empieza el que sigue en la cola y recibe el que termino.
            void seguirDescomprimiendo()
            {
                if (mDescompresor.activo())
                {
                    if (!mDescompresor.termino())
                        return;
                    mDescompresor.esperar();
                    const std::string nombre = nombreLimpio(mCola.empty() ? mDescompresor.destino().filename().string() : mCola.front().stem().string());
                    if (!mCola.empty())
                        mCola.erase(mCola.begin());
                    recibir(nombre);
                }
                if (!mCola.empty() && !mDescompresor.activo())
                    mDescompresor.empezar(mCola.front(), mRutas.mBase + "/mods");
            }

            void recibir(const std::string& nombre)
            {
                if (!mDescompresor.error().empty())
                {
                    mMensaje = mDescompresor.error();
                    return;
                }
                // Se sigue parado en el mismo lugar; si era justo este archivo, en el que sigue sin abrir.
                const auto filas = filasMods();
                const Mod* const elegido = mFila < static_cast<int>(filas.size()) ? &mMods[filas[mFila].mod] : nullptr;
                std::string antes = elegido ? elegido->mRuta.string() : "";
                if (elegido && !elegido->mArchivo.empty() && nombreLimpio(elegido->mArchivo.stem().string()) == nombre)
                {
                    antes.clear();
                    for (std::size_t i = static_cast<std::size_t>(filas[mFila].mod) + 1; i < mMods.size() && antes.empty(); ++i)
                        if (!mMods[i].mArchivo.empty())
                            antes = mMods[i].mRuta.string();
                }
                const int plugin = mFila < static_cast<int>(filas.size()) ? filas[mFila].plugin : -1;
                guardarTodo();
                revisar();
                const std::string base = mDescompresor.destino().string();
                std::vector<int> nuevos;
                for (int i = 0; i < static_cast<int>(mMods.size()); ++i)
                    if (const std::string r = mMods[i].mRuta.string(); r == base || r.compare(0, base.size() + 1, base + "/") == 0)
                        if (mMods[i].mArchivo.empty())
                            nuevos.push_back(i);
                // Con una sola parte se activa; con varias, solo la principal: el resto son opciones para elegir.
                for (const int i : nuevos)
                {
                    const std::string n = minusculas(mMods[i].mRuta.filename().string());
                    if (!mMods[i].mSoloMwse && (nuevos.size() == 1 || n.compare(0, 2, "00") == 0 || mMods[i].mRuta.string() == base))
                        mMods[i].mActivo = true;
                }
                revisarMaestros(mMods, mJuego);
                armarEfectos();
                guardarTodo();
                mMensaje = T(nuevos.empty() ? "{} no trae nada que OpenMW pueda usar."
                        : nuevos.size() > 1 ? "{}: trae varias partes, elegí cuáles activar."
                        : mMods[nuevos[0]].mSoloMwse ? "{} necesita MWSE: no sirve en OpenMW."
                                                     : "{}: listo y activado.",
                    nombre);
                const auto ahora = filasMods();
                int fila = nuevos.empty() ? 0 : -1;
                for (int i = 0; i < static_cast<int>(ahora.size()) && !nuevos.empty(); ++i)
                    if (mMods[ahora[i].mod].mRuta.string() == antes ? ahora[i].plugin == plugin
                                                                    : antes.empty() && ahora[i].plugin < 0 && ahora[i].mod == nuevos[0])
                        fila = i;
                if (nuevos.empty())
                    for (int i = 0; i < static_cast<int>(ahora.size()); ++i)
                        if (mMods[ahora[i].mod].mRuta.string() == antes && ahora[i].plugin == plugin)
                            fila = i;
                mFila = std::max(0, fila);
            }

            // "Mod / 01 Parte opcional": si no entra, se acorta el principio, que es lo que se repite.
            std::string nombreFila(const Mod& m, float maximo) const
            {
                std::string n = m.mBase ? T(m.mNombre) : m.mNombre;
                for (std::size_t i; d.ancho(F_texto, n) > maximo && (i = n.find(" / ", 5)) != std::string::npos;)
                    n = "… / " + n.substr(i + 3);
                return d.recorte(F_texto, n, maximo);
            }

            void irA(int mod)
            {
                const auto filas = filasMods();
                for (int i = 0; i < static_cast<int>(filas.size()); ++i)
                    if (filas[i].mod == mod && filas[i].plugin < 0)
                        mFila = i;
            }

            void dibujarMods()
            {
                const auto filas = filasMods();
                if (filas.empty())
                {
                    d.texto(F_titulo, 90, 210, T("Todavía no hay mods"), cTexto);
                    d.parrafo(F_texto, 90, 300, 1500,
                        T("Copialos a /data/openmw/mods, o a openmw/mods en un USB. Pueden estar comprimidos (.7z, .zip, .rar) como se "
                        "bajan de Nexus: se abren desde acá.\n"
                        "Tienen que ser mods para OpenMW o que no usen MWSE."),
                        cSuave);
                    return;
                }
                mFila = std::min<int>(mFila, static_cast<int>(filas.size()) - 1);
                constexpr int visibles = 12;
                acomodar(static_cast<int>(filas.size()), visibles);
                for (int i = 0; i < visibles && mTope + i < static_cast<int>(filas.size()); ++i)
                {
                    const FilaMod f = filas[mTope + i];
                    const Mod& m = mMods[f.mod];
                    const float y = 176 + i * 66.f;
                    const bool sel = mTope + i == mFila;
                    if (sel)
                        d.caja(90, y, 1080, 60, mMoviendo >= 0 ? Color{ cOro.r * .45f, cOro.g * .45f, cOro.b * .45f } : cFila);
                    if (sel)
                        d.caja(90, y, 6, 60, cOro);
                    if (!m.mArchivo.empty())
                    {
                        const bool ahora = mDescompresor.activo() && !mCola.empty() && mCola.front() == m.mArchivo;
                        const float avance = std::clamp(mDescompresor.avance(), 0.f, 1.f);
                        d.texto(F_texto, 122, y + 11, "+", cOro);
                        const std::string u = ahora ? std::to_string(static_cast<int>(avance * 100)) + " %" : T(enCola(m.mArchivo) ? "En espera" : "Comprimido");
                        d.texto(F_texto, 1140 - d.ancho(F_texto, u, .9f), y + 13, u, ahora ? cOro : cSuave, .9f);
                        d.texto(F_texto, 176, y + 11, d.recorte(F_texto, m.mNombre, 740), sel || ahora ? cTexto : cSuave);
                        if (ahora)
                        {
                            d.caja(176, y + 54, 964, 4, cSuave);
                            d.caja(176, y + 54, 964 * avance, 4, cOro);
                        }
                    }
                    else if (f.plugin < 0)
                    {
                        d.caja(120, y + 14, 32, 32, m.mActivo ? cOro : cSuave);
                        if (!m.mActivo)
                            d.caja(123, y + 17, 26, 26, cFondo);
                        else
                            d.texto(F_texto, 121, y + 10, "✓", cFondo);
                        d.texto(F_texto, 176, y + 11, nombreFila(m, m.mSoloMwse ? 700 : 960), m.mActivo ? cTexto : cSuave);
                        if (m.mSoloMwse)
                            d.texto(F_texto, 1140 - d.ancho(F_texto, T("No compatible"), .9f), y + 13, T("No compatible"), cAviso, .9f);
                    }
                    else
                    {
                        const Plugin& p = m.mPlugins[f.plugin];
                        static const char* const usos[] = { "No", "Sí", "Pasto" };
                        const bool mal = !p.mFalta.empty() && p.mUso != Uso::No;
                        d.texto(F_texto, 216, y + 13, d.recorte(F_texto, p.mNombre, 760, .9f),
                            mal ? cAviso : p.mUso == Uso::No ? cSuave : cTexto, .9f);
                        const std::string u = T(mal ? "Falta algo" : usos[static_cast<int>(p.mUso)]);
                        d.texto(F_texto, 1140 - d.ancho(F_texto, u, .9f), y + 13, u,
                            mal ? cAviso : p.mUso == Uso::No ? cSuave : p.mUso == Uso::Pasto ? cVerde : cOro, .9f);
                    }
                }
                flechas(static_cast<int>(filas.size()), visibles);
                const FilaMod f = filas[mFila];
                const Mod& m = mMods[f.mod];
                float y = 180;
                if (!m.mArchivo.empty())
                {
                    y = d.parrafo(F_texto, 1240, y, 600, m.mBase ? T(m.mNombre) : m.mNombre, cTexto) + 14;
                    std::error_code e;
                    const auto mb = fs::file_size(m.mArchivo, e) >> 20;
                    y = d.parrafo(F_texto, 1240, y, 600, mb ? T("Mod comprimido, {} MB", std::to_string(mb)) : T("Mod comprimido, menos de 1 MB"), cSuave, .9f);
                    y = d.parrafo(F_texto, 1240, y + 14, 600, m.mArchivo.string(), cSuave, .75f);
                    d.parrafo(F_texto, 1240, y + 24, 600,
                        T("Apretá ✕ para descomprimirlo en /data/openmw/mods. Podés poner varios en espera. Después el archivo original se puede borrar."), cSuave, .9f);
                }
                else if (f.plugin < 0)
                {
                    y = d.parrafo(F_texto, 1240, y, 600, m.mBase ? T(m.mNombre) : m.mNombre, cTexto) + 14;
                    if (m.mSoloMwse)
                        y = d.parrafo(F_texto, 1240, y, 600, T("Solo funciona con MWSE, un programa de PC para el Morrowind original. En OpenMW no hace nada."), cAviso, .9f) + 14;
                    else if (m.mMwse && !m.mScripts)
                        y = d.parrafo(F_texto, 1240, y, 600, T("Trae una parte para MWSE que en OpenMW no funciona. El resto se carga igual."), cAviso, .9f) + 14;
                    if (!m.mPlugins.empty())
                        y = d.parrafo(F_texto, 1240, y, 600, m.mPlugins.size() == 1 ? T("1 plugin") : T("{} plugins", std::to_string(m.mPlugins.size())), cSuave, .9f);
                    else if (!m.mEfectos.empty())
                        y = d.parrafo(F_texto, 1240, y, 600, T("Trae efectos de posprocesado. Al activarlo aparecen al final de Gráficos."), cSuave, .9f);
                    else if (m.mBsa.empty() && !m.mSoloMwse)
                        y = d.parrafo(F_texto, 1240, y, 600, T("Solo reemplaza archivos (modelos, texturas, sonidos)."), cSuave, .9f);
                    if (!m.mBsa.empty())
                        y = d.parrafo(F_texto, 1240, y, 600, m.mBsa.size() == 1 ? T("1 archivo BSA") : T("{} archivos BSA", std::to_string(m.mBsa.size())), cSuave, .9f);
                    y = d.parrafo(F_texto, 1240, y + 14, 600, m.mRuta.string(), cSuave, .75f);
                    d.parrafo(F_texto, 1240, y + 24, 600, T("Si dos mods cambian lo mismo, gana el que está más abajo."), cSuave, .9f);
                }
                else
                {
                    const Plugin& p = m.mPlugins[f.plugin];
                    y = d.parrafo(F_texto, 1240, y, 600, p.mNombre, cTexto) + 14;
                    if (!p.mFalta.empty())
                        y = d.parrafo(F_texto, 1240, y, 600, T("Necesita {}, que no está activo. No se va a cargar.", p.mFalta), cAviso, .9f) + 14;
                    if (!p.mMaestros.empty())
                    {
                        std::string t;
                        for (std::size_t i = 0; i < p.mMaestros.size(); ++i)
                            t += (i ? ", " : "") + p.mMaestros[i];
                        y = d.parrafo(F_texto, 1240, y, 600, T("Usa: {}", t), cSuave, .9f) + 14;
                    }
                    d.parrafo(F_texto, 1240, y, 600, T("Poné Pasto solo en los plugins de pasto (groundcover)."), cSuave, .9f);
                }
            }

            // ------------------------------------------------------------ opciones
            const std::vector<Opcion>& opciones() const { return mPagina == 2 ? graficos() : juego(); }
            int cantidad() const { return static_cast<int>(opciones().size() + (mPagina == 2 ? mEfectos.size() : 0)); }

            std::string leer(const Clave& c) const
            {
                if (c.seccion[0] == '\0')
                    return mEstado.propio(c.clave, "");
                return mAjustes.leer(c.seccion, c.clave, mFabrica.leer(c.seccion, c.clave, ""));
            }

            static std::vector<std::string> partes(const char* v)
            {
                std::vector<std::string> r(1);
                for (; *v; ++v)
                    if (*v == '|')
                        r.emplace_back();
                    else
                        r.back() += *v;
                return r;
            }

            static bool igual(const std::string& a, const std::string& b)
            {
                char *x, *y;
                const double p = std::strtod(a.c_str(), &x), q = std::strtod(b.c_str(), &y);
                if (!a.empty() && !b.empty() && !*x && !*y)
                    return p - q < 1e-4 && q - p < 1e-4;
                return a == b;
            }

            // -1: tiene un valor que no esta en la lista
            int elegido(const Opcion& o) const
            {
                bool vacio = true;
                for (const Clave& c : o.claves)
                    vacio &= leer(c).empty();
                if (vacio)
                    return o.defecto;
                for (int i = 0; i < static_cast<int>(o.valores.size()); ++i)
                {
                    const auto p = partes(o.valores[i].second);
                    // Si la primera clave esta apagada alcanza con eso.
                    bool ok = igual(leer(o.claves[0]), p[0]);
                    for (std::size_t k = 1; ok && k < p.size() && !(p[0] == "false" && o.claves.size() > 1); ++k)
                        ok = igual(leer(o.claves[k]), p[k]);
                    if (ok)
                        return i;
                }
                return -1;
            }

            void elegir(const Opcion& o, int i)
            {
                const auto p = partes(o.valores[i].second);
                for (std::size_t k = 0; k < o.claves.size(); ++k)
                    if (o.claves[k].seccion[0] == '\0')
                        mEstado.mPropios[o.claves[k].clave] = p[k];
                    else
                        mAjustes.poner(o.claves[k].seccion, o.claves[k].clave, p[k]);
            }

            void armarEfectos()
            {
                mEfectos = { "bloomlinear", "adjustments" };
                for (const Mod& m : mMods)
                    if (m.mActivo)
                        for (const std::string& e : m.mEfectos)
                            if (std::find(mEfectos.begin(), mEfectos.end(), e) == mEfectos.end())
                                mEfectos.push_back(e);
            }

            std::vector<std::string> cadena() const
            {
                std::vector<std::string> r;
                std::string v = mAjustes.leer("Post Processing", "chain", ""), t;
                for (const char c : v + ",")
                    if (c == ',')
                    {
                        if (!t.empty())
                            r.push_back(t);
                        t.clear();
                    }
                    else if (c != ' ')
                        t += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                return r;
            }

            void tocarOpciones(Boton b)
            {
                const int n = cantidad();
                if (b == Arriba || b == Abajo)
                    mFila = (mFila + (b == Abajo ? 1 : n - 1)) % n;
                const int efecto = mFila - static_cast<int>(opciones().size());
                if (efecto >= 0)
                {
                    if (b != Izquierda && b != Derecha && b != Cruz)
                        return;
                    auto c = cadena();
                    const auto it = std::find(c.begin(), c.end(), mEfectos[efecto]);
                    if (it == c.end())
                        c.push_back(mEfectos[efecto]);
                    else
                        c.erase(it);
                    std::string t;
                    for (const std::string& e : c)
                        t += (t.empty() ? "" : ",") + e;
                    mAjustes.poner("Post Processing", "chain", t);
                    return;
                }
                const Opcion& o = opciones()[mFila];
                const int cuantos = static_cast<int>(o.valores.size()), ahora = elegido(o);
                if (b == Triangulo)
                    elegir(o, o.defecto);
                else if (b == Izquierda)
                    elegir(o, ahora < 0 ? o.defecto : std::max(0, ahora - 1));
                else if (b == Derecha)
                    elegir(o, ahora < 0 ? o.defecto : std::min(cuantos - 1, ahora + 1));
                else if (b == Cruz)
                    elegir(o, ahora < 0 ? o.defecto : (ahora + 1) % cuantos);
            }

            void dibujarOpciones()
            {
                const int n = cantidad();
                constexpr int visibles = 12;
                acomodar(n, visibles);
                std::vector<std::string> c;
                if (mPagina == 2)
                    c = cadena();
                for (int i = 0; i < visibles && mTope + i < n; ++i)
                {
                    const int k = mTope + i, e = k - static_cast<int>(opciones().size());
                    const float y = 176 + i * 66.f;
                    const bool sel = k == mFila;
                    std::string nombre, valor;
                    bool izq, der;
                    if (e < 0)
                    {
                        const Opcion& o = opciones()[k];
                        const int v = elegido(o);
                        nombre = T(o.nombre);
                        valor = T(v < 0 ? "Personalizado" : o.valores[v].first);
                        izq = v != 0;
                        der = v < 0 || v + 1 < static_cast<int>(o.valores.size());
                    }
                    else
                    {
                        nombre = T("Efecto: {}", mEfectos[e]);
                        const bool si = std::find(c.begin(), c.end(), mEfectos[e]) != c.end();
                        valor = T(si ? "Sí" : "No");
                        izq = si;
                        der = !si;
                    }
                    if (sel)
                    {
                        d.caja(90, y, 1080, 60, cFila);
                        d.caja(90, y, 6, 60, cOro);
                    }
                    d.texto(F_texto, 120, y + 11, nombre, sel ? cTexto : cSuave);
                    const float w = d.ancho(F_texto, valor);
                    d.texto(F_texto, 1106 - w, y + 11, valor, sel ? cOro : cTexto);
                    if (sel && izq)
                        d.texto(F_texto, 1066 - w, y + 11, "◀", cSuave);
                    if (sel && der)
                        d.texto(F_texto, 1118, y + 11, "▶", cSuave);
                }
                flechas(n, visibles);
                const int e = mFila - static_cast<int>(opciones().size());
                float y = d.parrafo(F_texto, 1240, 180, 600, e < 0 ? T(opciones()[mFila].nombre) : mEfectos[e], cTexto) + 14;
                d.parrafo(F_texto, 1240, y, 600,
                    T(e < 0 ? opciones()[mFila].ayuda : "Se aplica solo si Posprocesado está en Sí."), cSuave, .9f);
            }

            // ------------------------------------------------------------ listas
            void acomodar(int n, int visibles)
            {
                mFila = std::clamp(mFila, 0, std::max(0, n - 1));
                mTope = std::clamp(mTope, mFila - visibles + 1, mFila);
                mTope = std::clamp(mTope, 0, std::max(0, n - visibles));
            }

            void flechas(int n, int visibles)
            {
                if (n <= visibles)
                    return;
                const float alto = 66.f * visibles - 6, largo = std::max(40.f, alto * visibles / n);
                d.caja(1186, 176, 4, alto, cFila);
                d.caja(1186, 176 + (alto - largo) * mTope / (n - visibles), 4, largo, cSuave);
            }

            const Rutas& mRutas;
            Dibujo& d;
            Ajustes mAjustes, mFabrica;
            Estado mEstado;
            Juego mJuego;
            std::vector<Mod> mMods;
            std::vector<std::string> mEfectos;
            std::string mMensaje, mUltimoError, mCulpable;
            Descompresor mDescompresor;
            std::vector<fs::path> mCola; // el primero es el que se esta abriendo
            CopiaPartidas mCopia;
            bool mSinIdioma = false, mTrayendo = false;
            int mPagina = 0, mFila = 0, mTope = 0, mMoviendo = -1;
        };

        Boton traducir(const SDL_Event& e)
        {
            if (e.type == SDL_CONTROLLERBUTTONDOWN)
                switch (e.cbutton.button)
                {
                    case SDL_CONTROLLER_BUTTON_DPAD_UP: return Arriba;
                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return Abajo;
                    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return Izquierda;
                    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return Derecha;
                    case SDL_CONTROLLER_BUTTON_A: return Cruz;
                    case SDL_CONTROLLER_BUTTON_B: return Circulo;
                    case SDL_CONTROLLER_BUTTON_X: return Cuadrado;
                    case SDL_CONTROLLER_BUTTON_Y: return Triangulo;
                    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return L1;
                    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return R1;
                    case SDL_CONTROLLER_BUTTON_START: return Opciones;
                }
            if (e.type == SDL_KEYDOWN) // teclado USB y pruebas en PC
                switch (e.key.keysym.sym)
                {
                    case SDLK_UP: return Arriba;
                    case SDLK_DOWN: return Abajo;
                    case SDLK_LEFT: return Izquierda;
                    case SDLK_RIGHT: return Derecha;
                    case SDLK_RETURN: return Cruz;
                    case SDLK_ESCAPE: return Circulo;
                    case SDLK_x: return Cuadrado;
                    case SDLK_y: return Triangulo;
                    case SDLK_q: return L1;
                    case SDLK_e: return R1;
                    case SDLK_z: return L2;
                    case SDLK_c: return R2;
                    case SDLK_F1: return Opciones;
                }
            return Nada;
        }

        void aplicarEntorno(const Estado& e)
        {
            setenv("PS4_VIBRA", e.propio("vibracion", "1").c_str(), 1);
            setenv("PS4_TEXMAX", e.propio("texturas", "2048").c_str(), 1);
            setenv("PS4_LUZ", e.propio("luz", "1").c_str(), 1);
            setenv("OPENMW_RENDER_SCALE", e.propio("escala", "0.6667").c_str(), 1);
            const bool hilos = e.propio("hilos", "true") == "true";
            if (hilos) // el juego la borra cuando ya lleva un rato andando
            {
                int intentos = 0;
                if (std::ifstream f(sMarcaHilos); f)
                    f >> intentos;
                std::ofstream(sMarcaHilos) << intentos + 1 << "\n";
            }
            else
                std::remove(sMarcaHilos);
            setenv("OSG_THREADING", hilos ? "DrawThreadPerContext" : "SingleThreaded", 1);
            std::printf("[lanzador] escala 3D %s, dibujo en %s\n", e.propio("escala", "0.6667").c_str(),
                hilos ? "otro hilo" : "el hilo principal");
        }
    }

    bool prepararSinPantalla(const Rutas& rutas, std::string& error)
    {
        Dibujo d;
        Pantalla p(rutas, d);
        if (!p.elJuego().valido())
        {
            error = p.elJuego().mDatos.empty() ? "no encuentro Morrowind / Morrowind not found" : "falta Morrowind.ini / Morrowind.ini is missing";
            return false;
        }
        if (!p.guardarTodo() || !p.escribir(error))
            return false;
        aplicarEntorno(p.estado());
        return true;
    }

    // El pkg trae cientos de shaders ya compilados con el compilador de la consola. Compilarlos en el juego da tirones:
    // se copian una sola vez, mientras se ve el lanzador. Formato: por cada uno, 72 bytes de nombre, 4 de largo y los datos.
    static void copiarShaders(std::string origen, std::string destino)
    {
        std::error_code e;
        const auto largo = std::to_string(fs::file_size(origen, e));
        if (e)
            return;
        const std::string marca = destino + ".version";
        {
            std::string v;
            std::ifstream f(marca);
            if (std::getline(f, v) && v == largo)
                return;
        }
        const Uint32 antes = SDL_GetTicks();
        std::ifstream f(origen, std::ios::binary);
        char nombre[73] = {};
        std::uint32_t n;
        std::string datos;
        int copiados = 0, mal = 0;
        while (f.read(nombre, 72) && f.read(reinterpret_cast<char*>(&n), 4) && n < (1u << 20))
        {
            datos.resize(n);
            if (!f.read(datos.data(), n))
                break;
            const std::string a = destino + "/" + nombre;
            if (fs::file_size(a, e) == n && !e)
                continue;
            std::FILE* const o = std::fopen((destino + "/nuevo.tmp").c_str(), "wb");
            const bool bien = o != nullptr && std::fwrite(datos.data(), 1, n, o) == n;
            if (o != nullptr)
                std::fclose(o);
            if (bien && std::rename((destino + "/nuevo.tmp").c_str(), a.c_str()) == 0)
                ++copiados;
            else if (++mal > 3)
                break;
        }
        if (mal == 0)
            std::ofstream(marca) << largo << "\n";
        std::printf("[lanzador] shaders copiados: %d, con error: %d, en %u ms\n", copiados, mal, SDL_GetTicks() - antes);
    }

    bool ejecutar(const Rutas& rutas)
    {
        struct Copia
        {
            std::thread mHilo;
            ~Copia()
            {
                if (mHilo.joinable())
                    mHilo.join();
            }
        } copia;
        try
        {
            copia.mHilo = std::thread(copiarShaders, rutas.mApp + "/shaders.bin", rutas.mBase + "/cache/shaders");
        }
        catch (const std::exception& e)
        {
            std::printf("[lanzador] sin copia de shaders: %s\n", e.what());
        }
        Dibujo d;
        SDL_GLContext contexto = nullptr;
        bool pantalla = SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) == 0;
        std::printf("[lanzador] SDL: %s\n", pantalla ? "listo" : SDL_GetError());
        if (pantalla)
        {
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#ifdef __PS4__
            d.mVentana = SDL_CreateWindow("OpenMW", 0, 0, W, H, SDL_WINDOW_OPENGL);
#else
            d.mVentana = SDL_CreateWindow("OpenMW", 0, 0, 1280, 720, SDL_WINDOW_OPENGL);
#endif
            contexto = d.mVentana ? SDL_GL_CreateContext(d.mVentana) : nullptr;
            std::printf("[lanzador] ventana %s, contexto %s\n", d.mVentana ? "si" : "no", contexto ? "si" : "no");
            pantalla = contexto && d.iniciar(rutas.mApp);
            std::printf("[lanzador] dibujo %s\n", pantalla ? "listo" : "no");
        }
        bool jugar = false;
        if (!pantalla)
        {
            const std::string motivo = SDL_GetError();
            std::printf("[lanzador] sin pantalla: %s\n", motivo.c_str());
            // Sin los modulos graficos no hay nada que hacer: se avisa cual falta y se cierra.
            if (motivo.compare(0, 5, "Falta") == 0)
                throw std::runtime_error(motivo);
            std::string error;
            jugar = prepararSinPantalla(rutas, error);
            if (!jugar)
                std::printf("[lanzador] %s\n", error.c_str());
        }
        else
        {
            Pantalla p(rutas, d);
            std::vector<SDL_GameController*> mandos;
            Boton sostenido = Nada, palanca = Nada;
            Uint32 repetir = 0;
            bool gatillo[2] = {};
            for (bool seguir = true; seguir && !jugar;)
            {
                const Uint32 antes = SDL_GetTicks();
                SDL_Event e;
                while (seguir && !jugar && SDL_PollEvent(&e))
                {
                    if (e.type == SDL_QUIT)
                        seguir = false;
                    else if (e.type == SDL_CONTROLLERDEVICEADDED)
                        mandos.push_back(SDL_GameControllerOpen(e.cdevice.which));
                    else if (e.type == SDL_CONTROLLERBUTTONUP)
                        sostenido = Nada;
                    else if (e.type == SDL_CONTROLLERAXISMOTION
                        && (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY || e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX))
                    {
                        const bool vertical = e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY;
                        const Boton b = e.caxis.value < -20000 ? (vertical ? Arriba : Izquierda)
                            : e.caxis.value > 20000            ? (vertical ? Abajo : Derecha)
                                                               : Nada;
                        const bool delEje = vertical ? (palanca == Arriba || palanca == Abajo) : (palanca == Izquierda || palanca == Derecha);
                        if (b != Nada && palanca == Nada)
                        {
                            palanca = sostenido = b;
                            repetir = SDL_GetTicks() + 380;
                            jugar = p.tocar(b);
                        }
                        else if (std::abs(e.caxis.value) < 12000 && delEje)
                            palanca = sostenido = Nada;
                    }
                    else if (e.type == SDL_CONTROLLERAXISMOTION
                        && (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT || e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT))
                    {
                        bool& g = gatillo[e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT];
                        if (!g && e.caxis.value > 20000)
                            jugar = p.tocar(e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT ? R2 : L2);
                        g = e.caxis.value > (g ? 8000 : 20000);
                    }
                    else if (const Boton b = traducir(e); b != Nada)
                    {
                        jugar = p.tocar(b);
                        if (e.type == SDL_CONTROLLERBUTTONDOWN && b >= Arriba && b <= Derecha)
                        {
                            sostenido = b;
                            repetir = SDL_GetTicks() + 380;
                        }
                    }
                }
                if (!jugar && sostenido != Nada && SDL_TICKS_PASSED(SDL_GetTicks(), repetir))
                {
                    repetir = SDL_GetTicks() + 90;
                    p.tocar(sostenido);
                }
                p.dibujar();
                const Uint32 paso = SDL_GetTicks() - antes;
                if (paso < 16)
                    SDL_Delay(16 - paso);
            }
            if (jugar)
                aplicarEntorno(p.estado());
            else
                p.guardarTodo();
            for (SDL_GameController* m : mandos)
                if (m)
                    SDL_GameControllerClose(m);
            d.cerrar();
        }
        if (contexto)
            SDL_GL_DeleteContext(contexto);
        if (d.mVentana)
            SDL_DestroyWindow(d.mVentana);
        SDL_Quit();
        return jugar;
    }
}
