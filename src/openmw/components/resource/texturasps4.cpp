// Texturas de mods en PS4. Autor: MXV9
#include "texturasps4.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

#include <osg/GL>

#define BCDEC_IMPLEMENTATION
#define BCDEC_STATIC
#include "bcdec.h"

namespace Resource
{
    static int limite()
    {
        static const int valor = [] {
            const char* e = std::getenv("PS4_TEXMAX");
            const int v = e ? std::atoi(e) : 0;
            return v < 256 ? 2048 : std::min(v, 4096); // la consola no acepta mas de 4096
        }();
        return valor;
    }

    osg::ref_ptr<osg::Image> achicar(osg::ref_ptr<osg::Image> im)
    {
        if (!im || !im->isMipmap() || im->r() != 1 || (im->s() <= limite() && im->t() <= limite()))
            return im;
        const unsigned niveles = im->getNumMipmapLevels();
        unsigned k = 0;
        while (k + 4 < niveles && std::max(im->s() >> k, im->t() >> k) > limite())
            ++k;
        while (k > 0 && im->isCompressed() && (((im->s() >> k) | (im->t() >> k)) & 3))
            --k;
        if (k == 0)
            return im;
        const unsigned desde = im->getMipmapOffset(k), total = im->getTotalSizeInBytesIncludingMipmaps();
        if (desde >= total)
            return im;
        auto* datos = new unsigned char[total - desde];
        std::memcpy(datos, im->data() + desde, total - desde);
        osg::ref_ptr<osg::Image> r = new osg::Image;
        r->setFileName(im->getFileName());
        r->setImage(im->s() >> k, im->t() >> k, 1, im->getInternalTextureFormat(), im->getPixelFormat(), im->getDataType(), datos,
            osg::Image::USE_NEW_DELETE, im->getPacking());
        osg::Image::MipmapDataType mips;
        for (unsigned i = k + 1; i < niveles; ++i)
            mips.push_back(im->getMipmapOffset(i) - desde);
        r->setMipmapLevels(mips);
        r->setOrigin(im->getOrigin());
        return r;
    }

    bool ddsImposible(std::istream& in)
    {
        unsigned char h[32];
        const bool leida = static_cast<bool>(in.read(reinterpret_cast<char*>(h), sizeof(h)));
        in.clear();
        in.seekg(0);
        if (!leida || std::memcmp(h, "DDS ", 4) != 0)
            return false; // que lo diga el lector normal
        std::uint32_t v[5]; // alto, ancho, bytes, fondo, niveles
        std::memcpy(v, h + 12, sizeof(v));
        return v[0] == 0 || v[1] == 0 || v[0] > 16384 || v[1] > 16384 || v[3] > 2048 || v[4] > 64;
    }

    osg::ref_ptr<osg::Image> leerDdsModerno(std::istream& in)
    {
        const auto volver = [&]() -> osg::ref_ptr<osg::Image> {
            in.clear();
            in.seekg(0);
            return nullptr;
        };
        unsigned char h[148];
        if (!in.read(reinterpret_cast<char*>(h), 128) || std::memcmp(h, "DDS ", 4) != 0)
            return volver();
        const auto u32 = [&](int i) {
            std::uint32_t v;
            std::memcpy(&v, h + i, 4);
            return v;
        };
        const char* cc = reinterpret_cast<const char*>(h + 84);
        int tipo = 0; // 4, 5 o 7
        if (std::memcmp(cc, "ATI1", 4) == 0 || std::memcmp(cc, "BC4U", 4) == 0)
            tipo = 4;
        else if (std::memcmp(cc, "ATI2", 4) == 0 || std::memcmp(cc, "BC5U", 4) == 0)
            tipo = 5;
        else if (std::memcmp(cc, "DX10", 4) == 0)
        {
            if (!in.read(reinterpret_cast<char*>(h + 128), 20))
                return volver();
            const std::uint32_t f = u32(128);
            tipo = f >= 97 && f <= 99 ? 7 : f == 82 || f == 83 ? 5 : f == 79 || f == 80 ? 4 : 0;
        }
        int alto = static_cast<int>(u32(12)), ancho = static_cast<int>(u32(16));
        int niveles = static_cast<int>(std::clamp<std::uint32_t>(u32(28), 1, 15)); // archivos rotos traen cualquier cosa
        if (tipo == 0 || alto < 1 || ancho < 1 || alto > 16384 || ancho > 16384 || (u32(112) & 0x200))
            return volver();

        const int bloque = tipo == 4 ? 8 : 16;
        const auto largo = [&](int w, int a) { return static_cast<std::streamoff>((w + 3) / 4) * ((a + 3) / 4) * bloque; };
        // Sin comprimir ocupa cuatro veces mas: con la mitad del tamano queda igual.
        const int tope = std::max(512, limite() / 2);
        std::streamoff saltar = 0;
        while (niveles > 1 && std::max(ancho, alto) > tope)
        {
            saltar += largo(ancho, alto);
            ancho = std::max(1, ancho / 2);
            alto = std::max(1, alto / 2);
            --niveles;
        }
        if (saltar > 0 && !in.seekg(saltar, std::ios::cur))
            return volver();

        osg::Image::MipmapDataType mips;
        std::size_t total = 0;
        for (int i = 0, w = ancho, a = alto; i < niveles; ++i, w = std::max(1, w / 2), a = std::max(1, a / 2))
        {
            if (i > 0)
                mips.push_back(static_cast<unsigned>(total));
            total += static_cast<std::size_t>(w) * a * 4;
        }
        std::unique_ptr<unsigned char[]> datos(new unsigned char[total]);
        std::vector<unsigned char> origen;
        unsigned char* d = datos.get();
        for (int i = 0, w = ancho, a = alto; i < niveles; ++i, w = std::max(1, w / 2), a = std::max(1, a / 2))
        {
            origen.resize(static_cast<std::size_t>(largo(w, a)));
            if (!in.read(reinterpret_cast<char*>(origen.data()), static_cast<std::streamsize>(origen.size())))
                return volver();
            const unsigned char* s = origen.data();
            for (int y = 0; y < a; y += 4)
                for (int x = 0; x < w; x += 4, s += bloque)
                {
                    unsigned char b[16][4];
                    if (tipo == 7)
                        bcdec_bc7(s, b, 16);
                    else
                    {
                        unsigned char t[16][2];
                        if (tipo == 5)
                            bcdec_bc5(s, t, 8);
                        else
                        {
                            unsigned char g[16];
                            bcdec_bc4(s, g, 4);
                            for (int k = 0; k < 16; ++k)
                                t[k][0] = t[k][1] = g[k];
                        }
                        for (int k = 0; k < 16; ++k)
                        {
                            b[k][0] = t[k][0];
                            b[k][1] = t[k][1];
                            b[k][2] = t[k][0];
                            b[k][3] = 255;
                            if (tipo == 5) // mapa de relieve: el azul sale de los otros dos
                            {
                                const float nx = t[k][0] / 127.5f - 1.f, ny = t[k][1] / 127.5f - 1.f;
                                b[k][2] = static_cast<unsigned char>((std::sqrt(std::max(0.f, 1.f - nx * nx - ny * ny)) + 1.f) * 127.5f);
                            }
                        }
                    }
                    for (int j = 0; j < 4 && y + j < a; ++j)
                        std::memcpy(d + (static_cast<std::size_t>(y + j) * w + x) * 4, b[j * 4], static_cast<std::size_t>(std::min(4, w - x)) * 4);
                }
            d += static_cast<std::size_t>(w) * a * 4;
        }
        osg::ref_ptr<osg::Image> r = new osg::Image;
        r->setImage(ancho, alto, 1, GL_RGBA, GL_RGBA, GL_UNSIGNED_BYTE, datos.release(), osg::Image::USE_NEW_DELETE);
        if (!mips.empty())
            r->setMipmapLevels(mips);
        r->setOrigin(osg::Image::TOP_LEFT);
        return r;
    }
}
