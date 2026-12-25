// Menu de graficos dentro del juego para PS4 (touchpad). Autor: MXV9
#ifndef MWGUI_MENUPS4_H
#define MWGUI_MENUPS4_H
#include <chrono>
#include <string>
#include <vector>

namespace MyGUI
{
    class EditBox;
    class TextBox;
    class Widget;
}

namespace MWGui
{
    class MenuPS4
    {
    public:
        static MenuPS4& get();
        // Devuelve true si el boton es del menu y el juego no tiene que verlo.
        bool boton(int boton, bool apretado);
        bool abierto() const { return mFondo != nullptr; }
        void cuadro(); // una vez por cuadro

    private:
        struct Fila
        {
            MyGUI::TextBox *mNombre, *mValor;
        };
        void abrir();
        void cerrar();
        void dibujar();
        void mover(int d);
        void cambiar(int d);
        void aplicar(std::size_t opcion, int valor);
        int elegido(std::size_t opcion) const;
        std::string leer(const char* seccion, const char* clave) const;
        void poner(const char* seccion, const char* clave, const std::string& valor);
        void perfil(int p);
        int perfilActual() const;
        std::size_t filas() const;
        void contador();
        void medidor();
        void ajustarResolucion();

        MyGUI::Widget* mFondo = nullptr;
        MyGUI::Widget* mMarca = nullptr;
        MyGUI::TextBox *mPie = nullptr, *mCuenta = nullptr, *mFps = nullptr;
        MyGUI::EditBox* mAyuda = nullptr;
        std::vector<Fila> mFilas;
        std::size_t mFila = 0, mPrimera = 0;
        bool mApurado = false, mCambios = false, mReiniciar = false, mConfirmar = false, mPausa = false;
        bool mBotones[32] = {};
        int mRepite = 0, mSostenido = 0;
        std::chrono::steady_clock::time_point mCuando, mAntes, mDesde;
        int mCuadros = 0;
        float mPeor = 0.f;
        int mMostrar = -1;
        std::chrono::steady_clock::time_point mMedAntes, mMedDesde;
        int mMedCuadros = 0, mMedLargos = 0, mTotal = 0;
        float mMedPeor = 0.f;
        // resolucion automatica
        int mAuto = -1; // -1: todavia no se leyo
        float mAutoMaxima = 1.f, mAutoAntes = 0.f, mAutoPeor = 0.f;
        int mAutoCuadros = 0, mAutoLentas = 0, mAutoBuenas = 0, mAutoEspera = 0, mAutoSubir = 8;
        bool mAutoSaltar = false, mAutoProbando = false, mAutoSubio = false;
        std::chrono::steady_clock::time_point mAutoDesde, mAutoUltimo;
    };
}
#endif
