// Menu de graficos dentro del juego para PS4 (touchpad). Los cambios se ven al momento; el juego queda en pausa. Autor: MXV9
#include "menups4.hpp"

#if defined(__PS4__) || defined(MW_HOSTTEST)
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>

#include <MyGUI_EditBox.h>
#include <MyGUI_Gui.h>
#include <MyGUI_LayerManager.h>
#include <MyGUI_RenderManager.h>
#include <MyGUI_TextBox.h>
#include <MyGUI_Widget.h>
#include <SDL_gamecontroller.h>

#include <components/debug/debuglog.hpp>
#include <components/resource/resourcesystem.hpp>
#include <components/settings/values.hpp>

#include "../idioma.hpp"
#include "../lanzador_opciones.hpp"
#include "../mwbase/environment.hpp"
#include "../mwbase/inputmanager.hpp"
#include "../mwbase/mechanicsmanager.hpp"
#include "../mwbase/soundmanager.hpp"
#include "../mwbase/statemanager.hpp"
#include "../mwbase/windowmanager.hpp"
#include "../mwbase/world.hpp"
#include "../mwrender/postprocessor.hpp"
#include "../mwworld/cellstore.hpp"
#include "../mwworld/datetimemanager.hpp"
#include "../mwworld/ptr.hpp"

extern "C"
{
    int PS4_Relanzar = 0;
#ifdef __PS4__
    void Ps4Heap_GetStats(std::size_t* arena, std::size_t* used, std::size_t* peak);
    extern unsigned long PS4_TexBytes, PS4_TexSubidas, PS4_Dibujos, PS4_Armados, PS4_ArmadosUs, PS4_EsperaUs, PS4_Presentados, PS4_VideoBytes;
    extern long PS4_Vivos[4];
#endif
}

namespace MWGui
{
    namespace
    {
        const std::string sBase = "/data/openmw/config/";
        using Lanzador::Opcion;

        std::vector<std::string> partes(const char* v)
        {
            std::vector<std::string> r(1);
            for (; *v; ++v)
                if (*v == '|')
                    r.emplace_back();
                else
                    r.back() += *v;
            return r;
        }

        bool igual(const std::string& a, const std::string& b)
        {
            char *x, *y;
            const double p = std::strtod(a.c_str(), &x), q = std::strtod(b.c_str(), &y);
            if (!a.empty() && !b.empty() && !*x && !*y)
                return std::abs(p - q) < 1e-4;
            return a == b;
        }

        // lanzador.cfg: clave=valor
        std::string leerPropio(const std::string& clave)
        {
            std::ifstream f(sBase + "lanzador.cfg");
            for (std::string l; std::getline(f, l);)
                if (l.compare(0, clave.size() + 1, clave + "=") == 0)
                    return l.substr(clave.size() + 1);
            return {};
        }

        void ponerPropio(const std::string& clave, const std::string& valor)
        {
            std::vector<std::string> lineas;
            {
                std::ifstream f(sBase + "lanzador.cfg");
                bool esta = false;
                for (std::string l; std::getline(f, l);)
                {
                    if (l.compare(0, clave.size() + 1, clave + "=") == 0)
                    {
                        l = clave + "=" + valor;
                        esta = true;
                    }
                    lineas.push_back(l);
                }
                if (!esta)
                    lineas.push_back(clave + "=" + valor);
            }
            {
                std::ofstream f(sBase + "lanzador.cfg.nuevo", std::ios::trunc);
                for (const std::string& l : lineas)
                    f << l << '\n';
                if (!f.flush())
                    return;
            }
            std::rename((sBase + "lanzador.cfg.nuevo").c_str(), (sBase + "lanzador.cfg").c_str());
        }

        template <class T>
        Settings::SettingValue<T>* hallar(const char* seccion, const char* clave)
        {
            try
            {
                return Settings::find<T>(seccion, clave);
            }
            catch (const std::exception&)
            {
                return nullptr;
            }
        }

        // opcion -> etiqueta, para cada perfil
        struct Paso
        {
            const char* mOpcion;
            const char* mValor[3];
        };
        const Paso sPerfiles[] = {
            { "Resolución 3D", { "540p", "720p", "900p" } },
            { "Distancia de visión", { "Corta", "Normal", "Larga" } },
            { "Agua", { "Simple", "Simple", "Con reflejos" } },
            { "Qué se refleja", { "Cielo", "Edificios", "Edificios" } },
            { "Luces a la vez", { "4", "8", "8" } },
            { "Luz por píxel", { "No", "No", "Sí" } },
            { "Filtro anisotrópico", { "No", "4x", "8x" } },
            { "Posprocesado", { "No", "No", "No" } },
        };
        const char* const sNombrePerfil[] = { "Rendimiento", "Equilibrado", "Calidad", "Propio" };
        enum : std::size_t
        {
            FilaPerfil = 0,
            FilaOpciones = 1
        };
    }

    MenuPS4& MenuPS4::get()
    {
        static MenuPS4 menu;
        return menu;
    }

    std::size_t MenuPS4::filas() const
    {
        return FilaOpciones + Lanzador::graficos().size() + 1; // perfil, opciones, volver al lanzador
    }

    std::string MenuPS4::leer(const char* seccion, const char* clave) const
    {
        if (seccion[0] == '\0')
        {
            // con la resolucion automatica la que se usa ahora puede ser menor que la elegida
            const std::string v = leerPropio(clave);
            return v.empty() && std::strcmp(clave, "escala") == 0 ? std::to_string(MWRender::PostProcessor::getRenderScale()) : v;
        }
        if (const auto* v = hallar<bool>(seccion, clave))
            return *v ? "true" : "false";
        if (const auto* v = hallar<int>(seccion, clave))
            return std::to_string(v->get());
        if (const auto* v = hallar<float>(seccion, clave))
            return std::to_string(v->get());
        if (const auto* v = hallar<std::string>(seccion, clave))
            return v->get();
        return {};
    }

    void MenuPS4::poner(const char* seccion, const char* clave, const std::string& valor)
    {
        if (seccion[0] == '\0')
        {
            ponerPropio(clave, valor);
            if (std::strcmp(clave, "fps") == 0)
                mMostrar = valor == "true";
            if (std::strcmp(clave, "escala") == 0 || std::strcmp(clave, "autores") == 0)
            {
                mAuto = -1;
                if (MWRender::PostProcessor* const pp = MWBase::Environment::get().getWorld()->getPostProcessor())
                    if (const std::string e = leerPropio("escala"); !e.empty())
                        pp->setRenderScale(static_cast<float>(std::atof(e.c_str())));
            }
            return;
        }
        if (auto* v = hallar<bool>(seccion, clave))
            v->set(valor == "true");
        else if (auto* v = hallar<int>(seccion, clave))
            v->set(std::atoi(valor.c_str()));
        else if (auto* v = hallar<float>(seccion, clave))
            v->set(static_cast<float>(std::atof(valor.c_str())));
        else if (auto* v = hallar<std::string>(seccion, clave))
            v->set(valor);
        if (std::strcmp(clave, "framerate limit") == 0)
            MWBase::Environment::get().setFrameRateLimit(static_cast<float>(std::atof(valor.c_str())));
    }

    int MenuPS4::elegido(std::size_t opcion) const
    {
        const Opcion& o = Lanzador::graficos()[opcion];
        for (std::size_t i = 0; i < o.valores.size(); ++i)
        {
            const auto p = partes(o.valores[i].second);
            bool si = true;
            for (std::size_t k = 0; k < o.claves.size() && si; ++k)
            {
                std::string v = leer(o.claves[k].seccion, o.claves[k].clave);
                if (v.empty())
                    v = partes(o.valores[o.defecto].second)[k];
                si = igual(v, p[k]);
            }
            if (si)
                return static_cast<int>(i);
        }
        return -1;
    }

    void MenuPS4::aplicar(std::size_t opcion, int valor)
    {
        const Opcion& o = Lanzador::graficos()[opcion];
        const auto p = partes(o.valores[valor].second);
        for (std::size_t k = 0; k < o.claves.size(); ++k)
            poner(o.claves[k].seccion, o.claves[k].clave, p[k]);
        mCambios = true;
        if (!o.vivo)
            mReiniciar = true;
        const Settings::CategorySettingVector changed = Settings::Manager::getPendingChanges();
        const MWBase::Environment& env = MWBase::Environment::get();
        env.getWorld()->processChangedSettings(changed);
        env.getWindowManager()->processChangedSettings(changed);
        Settings::Manager::resetPendingChanges();
    }

    int MenuPS4::perfilActual() const
    {
        const auto& g = Lanzador::graficos();
        for (int p = 0; p < 3; ++p)
        {
            bool si = true;
            for (const Paso& x : sPerfiles)
                for (std::size_t i = 0; i < g.size() && si; ++i)
                    if (std::strcmp(g[i].nombre, x.mOpcion) == 0)
                    {
                        const int e = elegido(i);
                        si = e >= 0 && std::strcmp(g[i].valores[e].first, x.mValor[p]) == 0;
                    }
            if (si)
                return p;
        }
        return 3;
    }

    void MenuPS4::perfil(int p)
    {
        const auto& g = Lanzador::graficos();
        for (const Paso& x : sPerfiles)
            for (std::size_t i = 0; i < g.size(); ++i)
                if (std::strcmp(g[i].nombre, x.mOpcion) == 0)
                    for (std::size_t v = 0; v < g[i].valores.size(); ++v)
                        if (std::strcmp(g[i].valores[v].first, x.mValor[p]) == 0 && elegido(i) != static_cast<int>(v))
                            aplicar(i, static_cast<int>(v));
    }

    void MenuPS4::abrir()
    {
        const MyGUI::IntSize view = MyGUI::RenderManager::getInstance().getViewSize();
        const int alto = 25, w = std::min(700, view.width - 40), n = std::max(6, (view.height - 40 - 140) / alto),
                  visibles = std::min<int>(n, static_cast<int>(filas())), h = visibles * alto + 140;
        MyGUI::Gui& gui = MyGUI::Gui::getInstance();
        mFondo = gui.createWidget<MyGUI::Widget>(
            "BlackBG", MyGUI::IntCoord(24, (view.height - h) / 2, w, h), MyGUI::Align::Default, "Notification");
        mFondo->setAlpha(0.86f);
        auto texto = [&](int x, int y, int ancho, int altura, MyGUI::Align a, const char* piel) {
            auto* t = mFondo->createWidget<MyGUI::TextBox>(piel, MyGUI::IntCoord(x, y, ancho, altura), MyGUI::Align::Default);
            t->setTextAlign(a);
            t->setFontHeight(19);
            t->setInheritsAlpha(false);
            t->setNeedMouseFocus(false);
            return t;
        };
        mMarca = mFondo->createWidget<MyGUI::Widget>("MW_Box", MyGUI::IntCoord(8, 40, w - 16, alto), MyGUI::Align::Default);
        mMarca->setInheritsAlpha(false);
        texto(18, 10, w / 2, 24, MyGUI::Align::Left | MyGUI::Align::VCenter, "SandBrightText")->setCaption(Idioma::T("Gráficos"));
        mCuenta = texto(w / 2, 10, w / 2 - 18, 24, MyGUI::Align::Right | MyGUI::Align::VCenter, "SandText");
        mFilas.clear();
        for (int i = 0; i < visibles; ++i)
            mFilas.push_back({ texto(18, 40 + i * alto, w * 6 / 10 - 18, alto, MyGUI::Align::Left | MyGUI::Align::VCenter, "SandText"),
                texto(w * 6 / 10, 40 + i * alto, w * 4 / 10 - 18, alto, MyGUI::Align::Right | MyGUI::Align::VCenter, "SandText") });
        mAyuda = mFondo->createWidget<MyGUI::EditBox>(
            "SandText", MyGUI::IntCoord(18, 46 + visibles * alto, w - 36, 52), MyGUI::Align::Default);
        mAyuda->setTextAlign(MyGUI::Align::Left | MyGUI::Align::Top);
        mAyuda->setInheritsAlpha(false);
        mAyuda->setNeedMouseFocus(false);
        mAyuda->setEditStatic(true);
        mAyuda->setEditMultiLine(true);
        mAyuda->setEditWordWrap(true);
        mAyuda->setFontHeight(19);
        mPie = texto(18, h - 34, w - 36, 26, MyGUI::Align::Left | MyGUI::Align::VCenter, "SandText");
        mConfirmar = false;
        mCambios = false;
        const MWBase::Environment& env = MWBase::Environment::get();
        if (env.getStateManager()->getState() == MWBase::StateManager::State_Running)
        {
            env.getWorld()->getTimeManager()->pause("menups4");
            mPausa = true;
        }
        dibujar();
    }

    void MenuPS4::cerrar()
    {
        if (mFondo == nullptr)
            return;
        MyGUI::Gui::getInstance().destroyWidget(mFondo);
        mFondo = mMarca = nullptr;
        mPie = mCuenta = nullptr;
        mAyuda = nullptr;
        mFilas.clear();
        mRepite = 0;
        if (mPausa)
            MWBase::Environment::get().getWorld()->getTimeManager()->unpause("menups4");
        mPausa = false;
        if (mCambios) // se guarda ya: en la consola es comun cerrar el juego sin salir
            Settings::Manager::saveUser(sBase + "settings.cfg");
        mCambios = false;
    }

    void MenuPS4::dibujar()
    {
        const auto& g = Lanzador::graficos();
        const std::size_t total = filas(), v = mFilas.size();
        if (mFila < mPrimera)
            mPrimera = mFila;
        if (mFila >= mPrimera + v)
            mPrimera = mFila - v + 1;
        const char* ayuda = "";
        for (std::size_t i = 0; i < v; ++i)
        {
            const std::size_t f = mPrimera + i;
            std::string nombre, valor;
            const char* a = "";
            if (f == FilaPerfil)
            {
                nombre = Idioma::T("Perfil");
                valor = Idioma::T(sNombrePerfil[perfilActual()]);
                a = "Cambia varias opciones juntas. Si va lento, probá Rendimiento.";
            }
            else if (f + 1 == total)
            {
                nombre = Idioma::T(mConfirmar ? "¿Seguro? Se pierde lo no guardado" : "Volver al lanzador");
                a = "Cierra la partida y abre el lanzador, para cambiar mods o aplicar lo que pide reiniciar.";
            }
            else
            {
                const Opcion& o = g[f - FilaOpciones];
                const int e = elegido(f - FilaOpciones);
                nombre = Idioma::T(o.nombre) + (o.vivo ? "" : " *");
                valor = Idioma::T(e < 0 ? "Otro" : o.valores[e].first);
                a = o.ayuda;
            }
            const bool actual = f == mFila;
            if (actual)
            {
                mMarca->setPosition(8, 40 + static_cast<int>(i) * mMarca->getHeight());
                ayuda = a;
                if (f + 1 != total)
                    valor = "< " + valor + " >";
            }
            mFilas[i].mNombre->setCaption(nombre);
            mFilas[i].mValor->setCaption(valor);
        }
        mAyuda->setCaption(Idioma::T(ayuda));
        mCuenta->setCaption(Idioma::T("{} de {}", std::to_string(mFila + 1), std::to_string(total)));
        mPie->setCaption(Idioma::T(mReiniciar ? "Lo que tiene * se aplica al volver a abrir el juego."
                                    : "Flechas: elegir y cambiar    Círculo: cerrar    * pide reiniciar"));
    }

    void MenuPS4::mover(int d)
    {
        const std::size_t n = filas();
        mFila = (mFila + n + d) % n;
        mConfirmar = false;
        dibujar();
    }

    void MenuPS4::cambiar(int d)
    {
        if (mFila == FilaPerfil)
        {
            const int p = perfilActual();
            perfil(p == 3 ? 1 : (p + 3 + d) % 3);
        }
        else if (mFila + 1 < filas())
        {
            const std::size_t o = mFila - FilaOpciones;
            const int n = static_cast<int>(Lanzador::graficos()[o].valores.size()), e = elegido(o);
            aplicar(o, e < 0 ? Lanzador::graficos()[o].defecto : (e + n + d) % n);
        }
        dibujar();
    }

    bool MenuPS4::boton(int b, bool apretado)
    {
        const bool antes = b >= 0 && b < 32 && mBotones[b];
        if (b >= 0 && b < 32)
            mBotones[b] = apretado;
        const bool dosPalancas = mBotones[SDL_CONTROLLER_BUTTON_LEFTSTICK] && mBotones[SDL_CONTROLLER_BUTTON_RIGHTSTICK];
        const bool abre = apretado && !antes && (b == SDL_CONTROLLER_BUTTON_BACK || dosPalancas);
        if (!abierto())
        {
            if (!abre)
                return b == SDL_CONTROLLER_BUTTON_BACK;
            const MWBase::Environment& env = MWBase::Environment::get();
            if (env.getWorld()->getPostProcessor() == nullptr
                || env.getWindowManager()->containsMode(GM_Loading) || env.getWindowManager()->containsMode(GM_LoadingWallpaper))
                return true;
            abrir();
            return true;
        }
        if (!apretado)
        {
            mRepite = 0;
            return b == SDL_CONTROLLER_BUTTON_BACK || b >= SDL_CONTROLLER_BUTTON_DPAD_UP;
        }
        if (abre || b == SDL_CONTROLLER_BUTTON_B)
        {
            cerrar();
            return true;
        }
        const int d = b == SDL_CONTROLLER_BUTTON_DPAD_UP ? 1
            : b == SDL_CONTROLLER_BUTTON_DPAD_DOWN      ? 2
            : b == SDL_CONTROLLER_BUTTON_DPAD_LEFT      ? 3
            : b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT     ? 4
                                                        : 0;
        if (d != 0)
        {
            d < 3 ? mover(d == 1 ? -1 : 1) : cambiar(d == 3 ? -1 : 1);
            mRepite = d;
            mCuando = std::chrono::steady_clock::now() + std::chrono::milliseconds(450);
            mSostenido = 0;
        }
        else if (b == SDL_CONTROLLER_BUTTON_A)
        {
            if (mFila + 1 < filas())
                cambiar(1);
            else if (!mConfirmar)
            {
                mConfirmar = true;
                dibujar();
            }
            else
            {
                cerrar();
                PS4_Relanzar = 1;
                MWBase::Environment::get().getStateManager()->requestQuit();
            }
        }
        return true;
    }

    void MenuPS4::contador()
    {
        const auto ahora = std::chrono::steady_clock::now();
        const float ms = std::chrono::duration<float, std::milli>(ahora - mAntes).count();
        mAntes = ahora;
        ++mCuadros;
        mPeor = std::max(mPeor, ms);
        const float t = std::chrono::duration<float>(ahora - mDesde).count();
        if (t < 0.5f)
            return;
        if (mMostrar < 0)
            mMostrar = leerPropio("fps") == "true";
        if (mMostrar != 0 && t < 5.f)
        {
            if (mFps == nullptr)
            {
                const MyGUI::IntSize view = MyGUI::RenderManager::getInstance().getViewSize();
                mFps = MyGUI::Gui::getInstance().createWidget<MyGUI::TextBox>(
                    "SandBrightText", MyGUI::IntCoord(view.width - 270, 6, 260, 22), MyGUI::Align::Default, "Notification");
                mFps->setTextAlign(MyGUI::Align::Right | MyGUI::Align::VCenter);
                mFps->setProperty("TextShadow", "true");
            }
            char fps[24], peor[24];
            std::snprintf(fps, sizeof(fps), "%.0f", mCuadros / t);
            std::snprintf(peor, sizeof(peor), "%.0f", mPeor);
            mFps->setCaption(Idioma::T("{} fps   peor {} ms", std::string(fps), std::string(peor)));
        }
        mDesde = ahora;
        mCuadros = 0;
        mPeor = 0.f;
        if (mFps != nullptr)
            mFps->setVisible(mMostrar != 0);
    }

    // Cada 10 segundos deja en ps4.log como viene andando: con eso se ve donde se va el tiempo.
    void MenuPS4::medidor()
    {
        const auto ahora = std::chrono::steady_clock::now();
        const float ms = std::chrono::duration<float, std::milli>(ahora - mMedAntes).count();
        mMedAntes = ahora;
        ++mMedCuadros;
        mMedPeor = std::max(mMedPeor, ms);
        mMedLargos += ms > 50.f;
        const float t = std::chrono::duration<float>(ahora - mMedDesde).count();
        if (t < 10.f)
            return;
        if (t < 60.f)
        {
            std::printf("[fps] %.1f por segundo, medio %.1f ms, peor %.0f ms, %d de %d tardaron mas de 50 ms", mMedCuadros / t,
                t * 1000 / mMedCuadros, mMedPeor, mMedLargos, mMedCuadros);
#ifdef __PS4__
            static unsigned long a[7];
            const unsigned long n[7] = { PS4_Dibujos, PS4_EsperaUs, PS4_Presentados, PS4_TexBytes, PS4_TexSubidas, PS4_Armados, PS4_ArmadosUs };
            const double p = std::max(1ul, n[2] - a[2]);
            std::printf(" | %.0f dibujos, espera de pantalla %.1f ms | texturas %.1f MB en %lu | %lu shaders en %.0f ms", (n[0] - a[0]) / p,
                (n[1] - a[1]) / p / 1000, (n[3] - a[3]) / 1048576., n[4] - a[4], n[5] - a[5], (n[6] - a[6]) / 1000.);
            std::memcpy(a, n, sizeof(a));
            std::printf(" | video %lu MB, %ld mallas, %ld texturas, %ld destinos, %ld shaders", PS4_VideoBytes >> 20, PS4_Vivos[0], PS4_Vivos[1],
                PS4_Vivos[2], PS4_Vivos[3]);
            std::size_t reservada, usada, maxima;
            Ps4Heap_GetStats(&reservada, &usada, &maxima);
            std::printf(" | RAM %zu MB, llego a %zu de %zu", usada >> 20, maxima >> 20, reservada >> 20);
#endif
            const MWBase::Environment& env = MWBase::Environment::get();
            if (env.getStateManager()->getState() == MWBase::StateManager::State_Running)
            {
                const MWWorld::Ptr jugador = env.getWorld()->getPlayerPtr();
                if (jugador.isInCell())
                {
                    const auto& pos = jugador.getRefData().getPosition().pos;
                    std::printf(" | %s (%.0f, %.0f, %.0f)", std::string(jugador.getCell()->getCell()->getDescription()).c_str(), pos[0], pos[1], pos[2]);
                }
            }
            std::printf("\n");
        }
        mMedDesde = ahora;
        mMedCuadros = mMedLargos = 0;
        mMedPeor = 0.f;
        if (mTotal == 0) // ya se ve el juego: a partir de aca solo cuenta si se cierra por un error
            std::ofstream(Lanzador::sMarcaHilos) << "0\n";
        if (mTotal >= 0 && (mTotal += 1) == 6) // un minuto sin caerse: dibujar en otro hilo anda bien
        {
            std::remove(Lanzador::sMarcaHilos);
            mTotal = -1;
        }
    }

    // Mide de a dos segundos. Si no se llega a los fps pedidos baja un escalon; si bajar no ayudo (el limite es el
    // procesador, no la grafica) vuelve atras y no insiste por un rato. Para subir espera a que sobre, cada vez mas.
    void MenuPS4::ajustarResolucion()
    {
        const auto ahora = std::chrono::steady_clock::now();
        const float ms = std::chrono::duration<float, std::milli>(ahora - mAutoUltimo).count();
        mAutoUltimo = ahora;
        if (mAuto < 0)
        {
            const std::string e = leerPropio("escala");
            mAuto = leerPropio("autores") == "true";
            mAutoMaxima = e.empty() ? MWRender::PostProcessor::getRenderScale() : static_cast<float>(std::atof(e.c_str()));
            mAutoLentas = mAutoBuenas = mAutoEspera = mAutoCuadros = 0;
            mAutoSubir = 8;
            mAutoProbando = mAutoSubio = false;
            mAutoSaltar = true;
        }
        if (mAuto == 0)
            return;
        const MWBase::Environment& env = MWBase::Environment::get();
        MWRender::PostProcessor* const pp = env.getStateManager()->getState() == MWBase::StateManager::State_Running
            ? env.getWorld()->getPostProcessor()
            : nullptr;
        // En menus y cargas no se mide; un tiron suelto (entrar a un lugar) tampoco cuenta.
        if (pp == nullptr || env.getWindowManager()->isGuiMode() || abierto() || ms > 250.f)
        {
            mAutoCuadros = 0;
            mAutoDesde = ahora;
            return;
        }
        if (mAutoCuadros++ == 0)
            mAutoDesde = ahora;
        const float t = std::chrono::duration<float>(ahora - mAutoDesde).count();
        if (t < 2.f)
            return;
        const float medio = t * 1000.f / mAutoCuadros;
        mAutoCuadros = 0;
        if (mAutoSaltar) // la primera medida despues de un cambio incluye el cambio
        {
            mAutoSaltar = false;
            return;
        }
        static constexpr float escalones[] = { 0.5f, 0.5834f, 0.6667f, 0.75f, 0.8334f, 1.f };
        const float limite = env.getFrameRateLimit(), pedido = 1000.f / (limite > 0.f ? std::min(limite, 60.f) : 60.f);
        const float actual = MWRender::PostProcessor::getRenderScale();
        const auto poner = [&](float escala) {
            pp->setRenderScale(std::min(escala, mAutoMaxima));
            mAutoSaltar = true;
            mAutoLentas = mAutoBuenas = 0;
            std::printf("[fps] resolucion automatica: %dp (%.1f ms por cuadro)\n",
                static_cast<int>(1080 * MWRender::PostProcessor::getRenderScale() + 0.5f), medio);
        };
        const auto menor = [&] { float r = actual; for (const float e : escalones) if (e < actual - 0.01f) r = e; return r; };
        const auto mayor = [&] { for (const float e : escalones) if (e > actual + 0.01f) return std::min(e, mAutoMaxima); return mAutoMaxima; };
        if (mAutoProbando)
        {
            mAutoProbando = false;
            if (medio > 0.95f * mAutoAntes)
            {
                poner(mayor());
                mAutoEspera = 30;
                return;
            }
        }
        if (mAutoEspera > 0)
        {
            --mAutoEspera;
            return;
        }
        if (medio > 1.12f * pedido)
        {
            mAutoBuenas = 0;
            if (++mAutoLentas < 2 || actual <= escalones[0] + 0.01f)
                return;
            if (mAutoSubio) // recien se habia subido y no alcanzo: la proxima vez se espera el doble
                mAutoSubir = std::min(mAutoSubir * 2, 128);
            mAutoSubio = false;
            mAutoAntes = medio;
            mAutoProbando = true;
            poner(menor());
        }
        else
        {
            mAutoLentas = 0;
            if (medio > 1.04f * pedido || ++mAutoBuenas < mAutoSubir)
                return;
            mAutoBuenas = 0;
            mAutoSubio = false;
            if (actual < mAutoMaxima - 0.01f)
            {
                poner(mayor());
                mAutoSubio = true;
            }
        }
    }

    void MenuPS4::cuadro()
    {
        medidor();
        ajustarResolucion();
#ifdef __PS4__
        // Con muchas mallas vivas se suelta antes lo que ya no se ve.
        if (mMedCuadros % 60 == 30)
        {
            const bool lleno = PS4_Vivos[0] > (mApurado ? 9000 : 12000);
            if (lleno || mApurado)
                MWBase::Environment::get().getResourceSystem()->setExpiryDelay(lleno ? 0.5 : Settings::cells().mCacheExpiryDelay);
            mApurado = lleno;
        }
#endif
        contador();
        if (abierto() && mRepite != 0 && ++mSostenido > 6 && std::chrono::steady_clock::now() >= mCuando)
        {
            const int d = mRepite;
            mCuando = std::chrono::steady_clock::now() + std::chrono::milliseconds(110);
            if (d < 3)
                mover(d == 1 ? -1 : 1);
        }
    }
}
#endif
