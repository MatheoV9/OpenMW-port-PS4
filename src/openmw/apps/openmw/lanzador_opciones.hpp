// Opciones de graficos: las usan el lanzador y el menu dentro del juego. Autor: MXV9
#ifndef OPENMW_PS4_LANZADOR_OPCIONES_H
#define OPENMW_PS4_LANZADOR_OPCIONES_H
#include <string>
#include <utility>
#include <vector>

namespace Lanzador
{
        // Existe mientras el dibujo en otro hilo no demostro que anda.
#ifdef MW_HOSTTEST
        inline const char* const sMarcaHilos = "hilos-probando";
#else
        inline const char* const sMarcaHilos = "/data/openmw/config/hilos-probando";
#endif
        struct Clave
        {
            const char *seccion, *clave; // seccion vacia: ajuste propio del lanzador
        };
        struct Opcion
        {
            const char *nombre, *ayuda;
            std::vector<Clave> claves;
            std::vector<std::pair<const char*, const char*>> valores; // etiqueta, valores separados por '|'
            int defecto;
            bool vivo = false; // se puede cambiar con el juego corriendo
        };
#define SINO                                                                                                           \
    {                                                                                                                  \
        { "No", "false" }, { "Sí", "true" }                                                                            \
    }

        inline const std::vector<Opcion>& graficos()
        {
            static const std::vector<Opcion> o{
                { "Resolución 3D", "Tamaño al que se dibuja el mundo. Los menús quedan siempre en 1080p. Es lo que más cambia los fps.",
                    { { "", "escala" } }, { { "540p", "0.5" }, { "720p", "0.6667" }, { "900p", "0.8334" }, { "1080p", "1" } }, 1, true },
                { "Resolución automática", "Baja la resolución 3D cuando los fps caen y la vuelve a subir cuando sobra. Nunca pasa la que elegiste.",
                    { { "", "autores" } }, SINO, 0, true },
                { "Mostrar fps", "Un contador arriba a la derecha.", { { "", "fps" } }, SINO, 0, true },
                { "Límite de fps", "Con 30 el movimiento es más parejo si la consola no llega a 60.", { { "Video", "framerate limit" } },
                    { { "30", "30" }, { "60", "60" }, { "Sin límite", "0" } }, 1, true },
                { "Distancia de visión", "Más lejos se ve mejor y cuesta más.", { { "Camera", "viewing distance" } },
                    { { "Corta", "4096" }, { "Normal", "7168" }, { "Larga", "12288" }, { "Muy larga", "20480" }, { "Máxima", "40960" } }, 1, true },
                { "Mundo optimizado", "Junta los objetos vecinos en un solo dibujo y permite ver terreno lejano. Da muchos más fps en exteriores.",
                    { { "Terrain", "distant terrain" }, { "Terrain", "object paging active grid" } }, { { "No", "false|false" }, { "Sí", "true|true" } }, 1 },
                { "Sombras", "Sombras del sol. Cada nivel suma más objetos y cuesta más.",
                    { { "Shadows", "enable shadows" }, { "Shadows", "actor shadows" }, { "Shadows", "player shadows" },
                        { "Shadows", "object shadows" }, { "Shadows", "terrain shadows" } },
                    { { "No", "false|false|false|false|false" }, { "Personajes", "true|true|true|false|false" },
                        { "Personajes y objetos", "true|true|true|true|false" }, { "Todo", "true|true|true|true|true" } },
                    0 },
                { "Calidad de sombras", "Tamaño del mapa de sombras.", { { "Shadows", "shadow map resolution" } },
                    { { "Baja", "512" }, { "Media", "1024" }, { "Alta", "2048" } }, 1 },
                { "Sombras en interiores", "", { { "Shadows", "enable indoor shadows" } }, SINO, 0 },
                { "Agua", "La simple es la del juego original. Las otras vuelven a dibujar la escena una o dos veces más.",
                    { { "Water", "shader" }, { "Water", "refraction" } },
                    { { "Simple", "false|false" }, { "Con reflejos", "true|false" }, { "Reflejos y transparencia", "true|true" } }, 0, true },
                { "Calidad del reflejo", "", { { "Water", "rtt size" } }, { { "Baja", "256" }, { "Media", "512" }, { "Alta", "1024" } }, 1, true },
                { "Qué se refleja", "", { { "Water", "reflection detail" } },
                    { { "Cielo", "0" }, { "Terreno", "1" }, { "Edificios", "2" }, { "Objetos", "3" }, { "Personajes", "4" }, { "Todo", "5" } }, 2, true },
                { "Luces a la vez", "Cuántas luces iluminan cada objeto.", { { "Shaders", "max lights" } },
                    { { "4", "4" }, { "8", "8" }, { "16", "16" } }, 1, true },
                { "Luz por píxel", "Iluminación más suave. Cuesta más.", { { "Shaders", "force per pixel lighting" } }, SINO, 0, true },
                { "Texturas de mods HD", "Tamaño máximo. Las de 4096 llenan la memoria y a 1080p casi no se notan.", { { "", "texturas" } },
                    { { "Hasta 1024", "1024" }, { "Hasta 2048", "2048" }, { "Hasta 4096", "4096" } }, 1 },
                { "Mapas de relieve y brillo", "Usa las texturas _n y _spec que traen algunos mods.",
                    { { "Shaders", "auto use object normal maps" }, { "Shaders", "auto use object specular maps" },
                        { "Shaders", "auto use terrain normal maps" }, { "Shaders", "auto use terrain specular maps" } },
                    { { "No", "false|false|false|false" }, { "Sí", "true|true|true|true" } }, 0 },
                { "Niebla radial", "La niebla depende de la distancia real y no cambia al girar la cámara.", { { "Fog", "radial fog" } }, SINO, 0 },
                { "Niebla exponencial", "Transición más natural con la distancia.", { { "Fog", "exponential fog" } }, SINO, 0 },
                { "Fundir horizonte con el cielo", "Disimula el borde donde termina el mundo.", { { "Fog", "sky blending" } }, SINO, 0 },
                { "Partículas suaves", "Humo y magia sin cortes contra las paredes.", { { "Shaders", "soft particles" } }, SINO, 0 },
                { "Filtro anisotrópico", "Texturas más nítidas de costado.", { { "General", "anisotropy" } },
                    { { "No", "0" }, { "2x", "2" }, { "4x", "4" }, { "8x", "8" }, { "16x", "16" } }, 2, true },
                { "Campo de visión", "", { { "Camera", "field of view" } },
                    { { "55", "55" }, { "60", "60" }, { "70", "70" }, { "80", "80" }, { "90", "90" }, { "100", "100" } }, 1, true },
                { "Distancia del pasto", "Para mods de pasto (groundcover).", { { "Groundcover", "rendering distance" } },
                    { { "Corta", "3072" }, { "Normal", "6144" }, { "Larga", "10240" } }, 1 },
                { "Densidad del pasto", "", { { "Groundcover", "density" } },
                    { { "25 %", "0.25" }, { "50 %", "0.5" }, { "75 %", "0.75" }, { "100 %", "1.0" } }, 1 },
                { "Dibujar en otro hilo", "Usa dos núcleos para dibujar: da muchos más fps. Si una vez falla al empezar, la próxima arranca con uno solo.",
                    { { "", "hilos" } }, SINO, 1 },
                { "Posprocesado", "Permite usar efectos de pantalla, que se eligen en el lanzador. Los que piden normales de la escena no funcionan en la consola.",
                    { { "Post Processing", "enabled" } }, SINO, 0, true },
            };
            return o;
        }
#undef SINO
}
#endif
