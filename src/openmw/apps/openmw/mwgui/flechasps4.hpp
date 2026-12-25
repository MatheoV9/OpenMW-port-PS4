#ifndef MWGUI_FLECHASPS4_H
#define MWGUI_FLECHASPS4_H

#include <array>
#include <functional>
#include <vector>

#include <MyGUI_Prerequest.h>
#include <MyGUI_Types.h>

namespace MWGui
{
    /// Recorre con las flechas cualquier ventana de MyGUI: lleva el puntero de un elemento a otro y mueve los
    /// deslizadores. Lo usa la ventana de opciones, que en OpenMW solo se maneja con puntero.
    class FlechasPS4
    {
    public:
        using Mover = std::function<void(int, int)>;

        static FlechasPS4& get();

        /// @return si el boton ya quedo atendido
        bool boton(int boton, MyGUI::Widget* raiz, const Mover& mover);
        void soltar(int boton);
        /// Una vez por cuadro. raiz es nulo si no hay ventana que recorrer.
        void cuadro(float dt, MyGUI::Widget* raiz, const Mover& mover);
        /// Se cambio de pestana: elegir el primer elemento.
        void primero() { mEspera = 3; }

    private:
        struct Lugar
        {
            MyGUI::Widget* mW = nullptr;
            MyGUI::IntCoord mC;
            MyGUI::ScrollView* mVista = nullptr;
            MyGUI::ListBox* mLista = nullptr;
            size_t mItem = 0;
        };

        void juntar(MyGUI::Widget* w, MyGUI::ScrollView* vista, std::vector<Lugar>& en) const;
        bool elegir(const Lugar& cual, MyGUI::Widget* raiz, const Mover& mover);
        bool mover(int direccion, MyGUI::Widget* raiz, const Mover& mover);
        bool deslizar(MyGUI::ScrollBar* barra, int sentido, const Mover& mover);
        MyGUI::ListBox* listaAbierta() const;
        void marcar(const MyGUI::IntCoord* c);

        MyGUI::Widget* mActual = nullptr;
        size_t mItem = 0;
        MyGUI::IntPoint mPuesto{ -1, -1 };
        std::array<MyGUI::Widget*, 4> mMarca{};
        int mTecla = -1;
        float mTiempo = 0.f;
        int mEspera = 0;
        MyGUI::Widget* mRaiz = nullptr;
    };
}

#endif
