#include "flechasps4.hpp"

#include <algorithm>
#include <cmath>

#include <SDL_gamecontroller.h>

#include <MyGUI_Button.h>
#include <MyGUI_ComboBox.h>
#include <MyGUI_EditBox.h>
#include <MyGUI_Gui.h>
#include <MyGUI_ImageBox.h>
#include <MyGUI_InputManager.h>
#include <MyGUI_ListBox.h>
#include <MyGUI_ScrollBar.h>
#include <MyGUI_ScrollView.h>
#include <MyGUI_TabControl.h>
#include <MyGUI_TabItem.h>

#include <components/lua_ui/widget.hpp>

namespace MWGui
{
    namespace
    {
        enum Direccion
        {
            Arriba,
            Abajo,
            Izquierda,
            Derecha
        };

        int direccionDe(int boton)
        {
            switch (boton)
            {
                case SDL_CONTROLLER_BUTTON_DPAD_UP:
                    return Arriba;
                case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                    return Abajo;
                case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                    return Izquierda;
                case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                    return Derecha;
                default:
                    return -1;
            }
        }

        int hueco(int a0, int a1, int b0, int b1)
        {
            return std::max({ 0, b0 - a1, a0 - b1 });
        }
    }

    FlechasPS4& FlechasPS4::get()
    {
        static FlechasPS4 unica;
        return unica;
    }

    void FlechasPS4::juntar(MyGUI::Widget* w, MyGUI::ScrollView* vista, std::vector<Lugar>& en) const
    {
        if (w == nullptr || !w->getVisible())
            return;

        const auto poner = [&](MyGUI::Widget* cual) {
            const MyGUI::IntCoord c = cual->getAbsoluteCoord();
            if (c.width > 6 && c.height > 6 && cual->getInheritedEnabled())
                en.push_back({ cual, c, vista, nullptr, 0 });
        };

        if (auto* fichas = w->castType<MyGUI::TabControl>(false))
        {
            if (fichas->getItemCount() > 0 && fichas->getIndexSelected() != MyGUI::ITEM_NONE)
                juntar(fichas->getItemSelected(), vista, en);
            return;
        }
        if (auto* barra = w->castType<MyGUI::ScrollBar>(false))
        {
            if (!barra->getVerticalAlignment() && barra->getScrollRange() > 1)
                poner(w);
            return;
        }
        if (auto* lista = w->castType<MyGUI::ListBox>(false))
        {
            if (lista->getInheritedEnabled())
                for (size_t i = 0; i < lista->getItemCount(); ++i)
                {
                    const MyGUI::Widget* linea = lista->getWidgetByIndex(i);
                    if (linea == nullptr || !linea->getVisible())
                        continue;
                    const MyGUI::IntCoord c = linea->getAbsoluteCoord();
                    if (c.top >= lista->getAbsoluteTop() - 2 && c.bottom() <= lista->getAbsoluteCoord().bottom() + 2)
                        en.push_back({ w, c, vista, lista, i });
                }
            return;
        }
        if (w->castType<MyGUI::ComboBox>(false))
            return poner(w);
        if (auto* texto = w->castType<MyGUI::EditBox>(false))
        {
            if (!texto->getEditReadOnly() && !texto->getEditStatic())
                poner(w);
            return;
        }
        if (w->castType<MyGUI::Button>(false))
        {
            if (!w->eventMouseButtonClick.empty())
                poner(w);
            return;
        }
        if (const auto* lua = dynamic_cast<const LuaUi::WidgetExtension*>(w))
            if (lua->tieneClic())
                return poner(w);

        if (auto* otra = w->castType<MyGUI::ScrollView>(false))
            vista = otra;
        for (size_t i = 0; i < w->getChildCount(); ++i)
            juntar(w->getChildAt(i), vista, en);
    }

    MyGUI::ListBox* FlechasPS4::listaAbierta() const
    {
        MyGUI::Widget* foco = MyGUI::InputManager::getInstance().getKeyFocusWidget();
        MyGUI::ListBox* lista = foco ? foco->castType<MyGUI::ListBox>(false) : nullptr;
        return lista && lista->isRootWidget() && lista->getInheritedVisible() ? lista : nullptr;
    }

    void FlechasPS4::marcar(const MyGUI::IntCoord* c)
    {
        if (c == nullptr)
        {
            for (MyGUI::Widget* w : mMarca)
                if (w)
                    w->setVisible(false);
            return;
        }
        const int g = 2;
        const MyGUI::IntCoord e(c->left - 3, c->top - 3, c->width + 6, c->height + 6);
        const std::array<MyGUI::IntCoord, 4> lados{ MyGUI::IntCoord(e.left, e.top, e.width, g),
            MyGUI::IntCoord(e.left, e.bottom() - g, e.width, g), MyGUI::IntCoord(e.left, e.top, g, e.height),
            MyGUI::IntCoord(e.right() - g, e.top, g, e.height) };
        for (size_t i = 0; i < 4; ++i)
        {
            if (!mMarca[i])
            {
                auto* w = MyGUI::Gui::getInstance().createWidget<MyGUI::ImageBox>(
                    "ImageBox", lados[i], MyGUI::Align::Default, "Notification");
                w->setImageTexture("white");
                w->setColour(MyGUI::Colour(1.f, 0.78f, 0.25f));
                w->setNeedMouseFocus(false);
                mMarca[i] = w;
            }
            mMarca[i]->setCoord(lados[i]);
            mMarca[i]->setVisible(true);
        }
    }

    bool FlechasPS4::elegir(const Lugar& cual, MyGUI::Widget* raiz, const Mover& mover)
    {
        if (cual.mVista)
        {
            // que quede a la vista
            const MyGUI::IntCoord v = cual.mVista->getAbsoluteCoord();
            MyGUI::IntPoint o = cual.mVista->getViewOffset();
            const int margen = std::min(cual.mC.height, 12);
            if (cual.mC.top - margen < v.top)
                o.top += v.top - cual.mC.top + margen;
            else if (cual.mC.bottom() + margen > v.bottom())
                o.top -= cual.mC.bottom() + margen - v.bottom();
            o.top = std::min(0, std::max(o.top, v.height - cual.mVista->getCanvasSize().height));
            if (cual.mC.left < v.left)
                o.left += v.left - cual.mC.left + 8;
            else if (cual.mC.right() + 24 > v.right())
                o.left -= cual.mC.right() + 24 - v.right();
            o.left = std::min(0, std::max(o.left, v.width - 24 - cual.mVista->getCanvasSize().width));
            if (o.top != cual.mVista->getViewOffset().top || o.left != cual.mVista->getViewOffset().left)
                cual.mVista->setViewOffset(o);
        }
        mActual = cual.mW;
        mItem = cual.mItem;

        MyGUI::IntCoord c = cual.mW->getAbsoluteCoord();
        if (cual.mLista)
        {
            const MyGUI::Widget* linea = cual.mLista->getWidgetByIndex(cual.mItem);
            if (linea != nullptr)
                c = linea->getAbsoluteCoord();
        }
        mPuesto.left = c.left + std::min(c.width / 2, 90);
        mPuesto.top = c.top + c.height * 3 / 5;
        if (auto* barra = cual.mW->castType<MyGUI::ScrollBar>(false))
        {
            const int punta = std::min(c.height, c.width / 4);
            mPuesto.left = c.left + punta
                + static_cast<int>((c.width - 2 * punta) * static_cast<float>(barra->getScrollPosition())
                    / static_cast<float>(barra->getScrollRange() - 1));
        }
        mover(mPuesto.left, mPuesto.top);
        return true;
    }

    bool FlechasPS4::deslizar(MyGUI::ScrollBar* barra, int sentido, const Mover& mover)
    {
        const int rango = static_cast<int>(barra->getScrollRange());
        const int antes = static_cast<int>(barra->getScrollPosition());
        const int paso = std::max(1, (rango - 1 + 10) / 20);
        const int ahora = std::clamp(antes + sentido * paso, 0, rango - 1);
        if (ahora != antes)
        {
            barra->setScrollPosition(static_cast<size_t>(ahora));
            barra->eventScrollChangePosition(barra, static_cast<size_t>(ahora));
        }
        return elegir({ barra, barra->getAbsoluteCoord(), nullptr, nullptr, 0 }, nullptr, mover);
    }

    bool FlechasPS4::mover(int d, MyGUI::Widget* raiz, const Mover& mover)
    {
        std::vector<Lugar> todos;
        juntar(raiz, nullptr, todos);
        if (todos.empty())
            return false;

        // Donde estamos: el ultimo elegido, o lo que este debajo del puntero si se movio con la palanca.
        const MyGUI::IntPoint p = MyGUI::InputManager::getInstance().getMousePosition();
        const bool mismo = mActual && std::abs(p.left - mPuesto.left) < 3 && std::abs(p.top - mPuesto.top) < 3;
        const Lugar* actual = nullptr;
        for (const Lugar& l : todos)
            if (mismo ? l.mW == mActual && (!l.mLista || l.mItem == mItem) : l.mC.inside(p))
                actual = &l;
        if (!actual)
        {
            // Nada elegido: el mas cercano al puntero, o el primero de la ventana.
            const Lugar* mejor = nullptr;
            long puntos = 0;
            for (const Lugar& l : todos)
            {
                const bool cerca = !mismo && raiz->getAbsoluteCoord().inside(p);
                const long s = cerca ? 1000L * hueco(l.mC.top, l.mC.bottom(), p.top, p.top)
                        + 300L * hueco(l.mC.left, l.mC.right(), p.left, p.left)
                                     : 10L * l.mC.top + l.mC.left;
                if (!mejor || s < puntos)
                    mejor = &l, puntos = s;
            }
            return elegir(*mejor, raiz, mover);
        }

        if (auto* barra = actual->mW->castType<MyGUI::ScrollBar>(false))
            if (d == Izquierda || d == Derecha)
                return deslizar(barra, d == Izquierda ? -1 : 1, mover);

        if (actual->mLista && (d == Arriba || d == Abajo))
        {
            // dentro de una lista se avanza de a uno y se desplaza sola
            const size_t otro = actual->mItem + (d == Arriba ? static_cast<size_t>(-1) : 1);
            if (otro < actual->mLista->getItemCount())
            {
                Lugar l = *actual;
                l.mItem = otro;
                const MyGUI::Widget* linea = l.mLista->getWidgetByIndex(otro);
                if (!linea || !linea->getVisible()
                    || linea->getAbsoluteCoord().bottom() > l.mLista->getAbsoluteCoord().bottom()
                    || linea->getAbsoluteTop() < l.mLista->getAbsoluteTop())
                    l.mLista->beginToItemAt(d == Arriba ? otro : otro > 2 ? otro - 2 : 0);
                return elegir(l, raiz, mover);
            }
        }

        const MyGUI::IntCoord& a = actual->mC;
        const Lugar* mejor = nullptr;
        long puntos = 0;
        // Dentro de una pagina que se desplaza, primero lo que sigue en esa pagina aunque todavia no se vea.
        const auto buscarEn = [&](const bool misma) {
            for (const Lugar& l : todos)
            {
                if (l.mW == actual->mW || (misma && l.mVista != actual->mVista))
                    continue;
                const MyGUI::IntCoord& c = l.mC;
                if (l.mVista && l.mVista != actual->mVista)
                {
                    const MyGUI::IntCoord v = l.mVista->getAbsoluteCoord();
                    if (c.bottom() > v.bottom() + 2 || c.top < v.top - 2)
                        if (!(d == Derecha || d == Izquierda) || c.top > v.bottom() + v.height
                            || c.bottom() < v.top - v.height)
                            continue; // no se ve
                }
                const int medioA = a.top + a.height / 2, medioC = c.top + c.height / 2;
                long lejos, costado;
                if (d == Arriba || d == Abajo)
                {
                    if (d == Abajo ? medioC <= medioA + 3 : medioC >= medioA - 3)
                        continue;
                    if (hueco(a.top + 4, a.bottom() - 4, c.top + 4, c.bottom() - 4) == 0)
                        continue; // esta al lado, no arriba ni abajo
                    lejos = hueco(a.top, a.bottom(), c.top, c.bottom());
                    costado = hueco(a.left, a.right(), c.left, c.right());
                }
                else
                {
                    const int xA = a.left + a.width / 2, xC = c.left + c.width / 2;
                    if (d == Derecha ? xC <= xA + 3 || c.left < a.left + 3 : xC >= xA - 3)
                        continue;
                    costado = hueco(a.top, a.bottom(), c.top, c.bottom());
                    if (costado > 24)
                    {
                        // a otro panel se puede pasar aunque no haya nada justo al lado
                        if (l.mVista == actual->mVista)
                            continue;
                        costado += 200;
                    }
                    lejos = hueco(a.left, a.right(), c.left, c.right());
                }
                const long s = 100 * lejos + 40 * costado + std::abs(a.left - c.left) + std::abs(medioA - medioC);
                if (!mejor || s < puntos)
                    mejor = &l, puntos = s;
            }
        };
        if (actual->mVista && (d == Arriba || d == Abajo))
            buscarEn(true);
        if (!mejor)
            buscarEn(false);
        return elegir(mejor ? *mejor : *actual, raiz, mover);
    }

    bool FlechasPS4::boton(int boton, MyGUI::Widget* raiz, const Mover& mover)
    {
        const int d = direccionDe(boton);

        if (MyGUI::ListBox* lista = listaAbierta())
        {
            const size_t n = lista->getItemCount();
            size_t i = lista->getIndexSelected();
            if (d == Arriba || d == Abajo)
            {
                i = i == MyGUI::ITEM_NONE ? 0 : d == Arriba ? (i == 0 ? 0 : i - 1) : std::min(i + 1, n - 1);
                lista->setIndexSelected(i);
                lista->beginToItemAt(i > 2 ? i - 2 : 0);
                mTecla = boton;
                mTiempo = -0.35f;
                return true;
            }
            if (d >= 0)
                return true;
            if (boton == SDL_CONTROLLER_BUTTON_A && i != MyGUI::ITEM_NONE)
            {
                lista->eventListSelectAccept(lista, i);
                lista->eventListChangePosition(lista, i);
                return true;
            }
            if (boton == SDL_CONTROLLER_BUTTON_B)
            {
                // La primera perdida de foco despues de un clic no cuenta: el puntero sigue encima.
                for (int k = 0; k < 2; ++k)
                {
                    MyGUI::InputManager::getInstance().setKeyFocusWidget(lista);
                    MyGUI::InputManager::getInstance().resetKeyFocusWidget();
                }
                return true;
            }
        }

        if (d >= 0)
        {
            mTecla = boton;
            mTiempo = -0.35f;
            return this->mover(d, raiz, mover);
        }

        // Cruz sobre un deslizador: nada, si no saltaria al lugar del puntero.
        if (boton == SDL_CONTROLLER_BUTTON_A && mActual)
        {
            const MyGUI::IntPoint p = MyGUI::InputManager::getInstance().getMousePosition();
            if (std::abs(p.left - mPuesto.left) >= 3 || std::abs(p.top - mPuesto.top) >= 3)
                return false;
            std::vector<Lugar> todos;
            juntar(raiz, nullptr, todos);
            for (const Lugar& l : todos)
                if (l.mW == mActual)
                    return l.mW->castType<MyGUI::ScrollBar>(false) != nullptr;
        }
        return false;
    }

    void FlechasPS4::soltar(int boton)
    {
        if (boton == mTecla)
            mTecla = -1;
    }

    void FlechasPS4::cuadro(float dt, MyGUI::Widget* raiz, const Mover& mover)
    {
        if (raiz == nullptr)
        {
            if (mRaiz)
                marcar(nullptr);
            mRaiz = nullptr;
            mActual = nullptr;
            mTecla = -1;
            return;
        }
        if (raiz != mRaiz)
        {
            mRaiz = raiz;
            primero();
        }
        std::vector<Lugar> todos;
        juntar(raiz, nullptr, todos);

        if (mEspera > 0 && --mEspera == 0)
        {
            mActual = nullptr;
            const Lugar* mejor = nullptr;
            for (const Lugar& l : todos)
                if (!mejor || 10 * l.mC.top + l.mC.left < 10 * mejor->mC.top + mejor->mC.left)
                    mejor = &l;
            if (mejor)
                elegir(*mejor, raiz, mover);
        }

        // El elegido puede haber desaparecido (la lista de botones se vuelve a armar).
        const Lugar* actual = nullptr;
        for (const Lugar& l : todos)
            if (l.mW == mActual && (!l.mLista || l.mItem == mItem))
                actual = &l;
        const MyGUI::IntPoint p = MyGUI::InputManager::getInstance().getMousePosition();
        const bool mismo = std::abs(p.left - mPuesto.left) < 3 && std::abs(p.top - mPuesto.top) < 3;
        if (!actual)
        {
            // misma lista armada de nuevo: el que quedo en ese lugar
            mActual = nullptr;
            if (mismo)
                for (const Lugar& l : todos)
                    if (l.mC.inside(p))
                    {
                        mActual = l.mW;
                        mItem = l.mItem;
                        actual = &l;
                    }
        }
        if (actual && mismo && mEspera == 0)
        {
            const MyGUI::IntCoord c = actual->mLista ? actual->mC : actual->mW->getAbsoluteCoord();
            marcar(&c);
        }
        else
            marcar(nullptr);

        if (mTecla >= 0)
        {
            mTiempo += dt;
            if (mTiempo >= 0.07f)
            {
                const int b = mTecla;
                boton(b, raiz, mover);
                mTiempo = 0.f;
            }
        }
    }
}
