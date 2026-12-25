<p>
  <a href="README.md"><img src="docs/en-off.svg" alt="English" height="40"></a>
  <a href="README.es.md"><img src="docs/es-on.svg" alt="Español" height="40"></a>
</p>

# OpenMW para PS4

Port de [OpenMW 0.51](https://openmw.org) para PS4 con GoldHEN. Permite jugar a Morrowind de forma nativa con **tu propia copia** del juego.

**Autor del port:** MXV9

> Este repo no incluye Morrowind y tampoco sirve para conseguirlo.

![Pestaña Gráficos del lanzador, con la lista de opciones y una explicación corta de la elegida](docs/launcher-es.jpg)

## Qué es

[OpenMW](https://openmw.org) es un motor libre y gratuito que ejecuta *The Elder Scrolls III: Morrowind*, el juego de rol que Bethesda sacó en 2002. Reemplaza al programa original y usa los archivos de tu copia del juego.

Este proyecto lleva OpenMW a la PS4. No es un emulador ni una transmisión desde la PC: el juego corre en la propia consola. Además agrega lo que hacía falta en una consola, como un lanzador, menús cómodos para el mando y una forma de instalar mods sin programas de PC.

En este repo está el código fuente del port, para quien quiera leerlo, aprender o mejorarlo.

## Qué tiene

- Un lanzador hecho para el mando, con gráficos, opciones del juego y mods. Está en inglés y en español.
- Mods, en carpetas o en archivos `.7z`, `.zip` y `.rar` que se descomprimen en la consola. Admite plugins, archivos BSA, texturas, Lua, pasto y efectos de posprocesado.
- Gráficos que se cambian mientras jugás: apretá el panel táctil.
- Una ventana de opciones que se maneja con las flechas.
- Vibración y luz del mando según la salud.

## Qué hace falta

- Una PS4 con GoldHEN.
- Tu propia copia de Morrowind para PC.

## Instalar

1. Instalá el pkg con GoldHEN. Las versiones publicadas están en [Releases](../../releases).
2. Copiá la carpeta entera de Morrowind de PC a `/data/openmw/Morrowind`. Tiene que incluir `Morrowind.ini` y `Data Files`.
3. Abrí OpenMW, elegí tu idioma y después **Jugar**.

Para cambiar el idioma más adelante, usá el botón **Idioma / Language** de la primera pestaña del lanzador. Los diálogos, las misiones y los objetos salen siempre en el idioma de tu copia de Morrowind.

### Mods

Copiá cada mod a `/data/openmw/mods`, en su propia carpeta o todavía comprimido, y activalo en la pestaña **Mods** del lanzador. También podés ponerlos en `openmw/mods` en un USB. Los que necesitan MWSE no funcionan en OpenMW.

### Si algo falla

| Archivo | Qué tiene |
| --- | --- |
| `/data/openmw/ps4.log` | La última sesión |
| `/data/openmw/ps4-anterior.log` | La sesión anterior a esa |
| `/data/openmw/cierre.log` | Solo aparece si el programa se cerró por un error |

Adjuntalos cuando avises de un problema.

## Qué hay en cada carpeta

| Carpeta | Contenido |
| --- | --- |
| `src/` | Archivos nuevos, escritos para el port. El lanzador está en `src/openmw/apps/openmw` |
| `patches/` | Cambios en archivos que ya existían en cada proyecto original |
| `sources.txt` | De dónde sale cada proyecto y en qué commit exacto |
| `build/` | Scripts y configuración para compilar |
| `runtime/` | Código que reemplaza o completa la biblioteca de C del SDK |
| `pkg/` | Armado del pkg |
| `simulator/` | Programa de Linux que ejecuta el programa de PS4, para probar sin la consola |
| `tools/` | Generadores de la letra del lanzador y de los mundos de prueba |

Los comentarios del código están en español.

## Licencia

GPL v3, igual que OpenMW. Cada proyecto de `patches/` y `src/` conserva su propia licencia. `runtime/ps4_heap.c` viene del port de Shipwright; ver `runtime/LICENSE-ps4-port.txt`.

Este proyecto no tiene relación con OpenMW, Bethesda ni Sony.
