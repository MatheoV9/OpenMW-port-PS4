#ifndef OPENMW_COMPONENTS_RESOURCE_TEXTURASPS4_H
#define OPENMW_COMPONENTS_RESOURCE_TEXTURASPS4_H

#include <istream>

#include <osg/Image>
#include <osg/ref_ptr>

namespace Resource
{
    /// Formatos que la consola no tiene (BC4, BC5 y BC7): se abren por software.
    /// @return nulo si el archivo es de otro formato; deja el archivo al principio.
    osg::ref_ptr<osg::Image> leerDdsModerno(std::istream& archivo);

    /// La cabecera dice un tamano imposible (archivo danado): abrirla pediria gigas de memoria.
    bool ddsImposible(std::istream& archivo);

    /// Saca los niveles mas grandes que el limite elegido en el lanzador (PS4_TEXMAX). Ahorra RAM y memoria de video.
    osg::ref_ptr<osg::Image> achicar(osg::ref_ptr<osg::Image> imagen);
}

#endif
