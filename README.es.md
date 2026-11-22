<div align="center">

[![English](https://img.shields.io/badge/lang-English-26163f?style=for-the-badge)](README.md)
[![Español](https://img.shields.io/badge/idioma-Espa%C3%B1ol-f57c1f?style=for-the-badge)](README.es.md)

<img src="docs/images/banner.jpg" alt="Pepperland, un port homebrew no oficial para Nintendo Switch" width="100%">

# Pepperland

**The Beatles: Rock Band (Xbox 360) en Nintendo Switch: un port homebrew no oficial.**<br>
El propio código del juego, traducido de antemano para el procesador de la Switch, con sus gráficos dibujados por
un renderizador Vulkan nativo. Trae tu propia copia del juego, desbloquea el port con ella en tu navegador (también
en el teléfono) y a tocar.

[![Última versión](https://img.shields.io/github/v/release/SantiBros/Pepperland-NX?style=for-the-badge&label=descargar&color=f57c1f&logo=github&logoColor=white)](../../releases)
[![Descargas](https://img.shields.io/github/downloads/SantiBros/Pepperland-NX/total?style=for-the-badge&label=descargas&color=26163f)](../../releases)
![Homebrew de Nintendo Switch](https://img.shields.io/badge/Nintendo%20Switch-homebrew-26163f?style=for-the-badge)
![Xbox 360](https://img.shields.io/badge/de-Xbox%20360-26163f?style=for-the-badge)
![Atmosphère](https://img.shields.io/badge/CFW-Atmosph%C3%A8re-26163f?style=for-the-badge)
[![Licencia: GPL-3.0](https://img.shields.io/badge/licencia-GPL--3.0-26163f?style=for-the-badge)](LICENSE)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-apoya%20el%20port-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white)](https://ko-fi.com/santibros)

**[⬇ Página del instalador](https://santibros.github.io/Pepperland-NX/)** · [Instalación](#instalación) · [Controles](#controles) · [Ajustes](#ajustes) · [Relojes](#relojes) · [Estado](#estado) · [Preguntas frecuentes](#preguntas-frecuentes) · [Cambios](CHANGELOG.md) · [Compilar](docs/BUILDING.md)

</div>

> [!IMPORTANT]
> **No se incluye ningún archivo del juego, ni en este repositorio ni en las versiones publicadas.** Necesitas tu
> propia copia de *The Beatles: Rock Band* para **Xbox 360**. Las versiones publicadas traen el port **bloqueado**:
> solo se abre con el `default.xex` de tu juego, en la [página del instalador](https://santibros.github.io/Pepperland-NX/)
> en tu navegador, o compilándolo tú a partir de tu juego en un ordenador. Por favor, no pidas archivos del juego en
> los issues y nunca los subas a ningún sitio, ni tampoco el `.nro` desbloqueado: contiene código hecho a partir del
> juego.
>
> Este port es solo para la **versión de Xbox 360**, la edición World (inglés, francés, alemán, español e italiano).
> Las versiones de PlayStation 3 y Wii son programas distintos y no funcionan.

## Características

- **El código real del juego, no un emulador.** Su código PowerPC se traduce a ARM64 de antemano con el
  [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) y se compila para la Switch; sus gráficos pasan por un
  renderizador Vulkan nativo sobre el driver NVK de Mesa.
- **Guitarra y bajo con el mando.** Los trastes en los botones superiores y B, Rasgueo automático (pulsa un traste a
  tiempo y la nota suena), palanca de trémolo en el stick derecho, o rasguea tú con la cruceta.
- **Tus propios botones.** En el propio menú del juego, elige un traste (o el Overdrive) y pulsa el botón que
  quieras para él: botones frontales, superiores, gatillos o los lados de la cruceta.
- **HD Rumble.** Un toque suave al acertar una nota y una vibración doble más sorda al fallar, sutil por defecto,
  con su intensidad del 20 % al 100 % o apagada. En los Joy-Con y el Pro Controller.
- **Un menú de Ajustes en el menú principal del juego**, con el estilo del propio juego y en sus cinco idiomas:
  fotogramas, resolución 3D, brillo, volumen, idioma, nombre del jugador (con el teclado de la Switch) y controles.
- **Menús sin las funciones online.** Se quitan las partes de Xbox LIVE, las clasificaciones y la Music Store, y el
  resto de cada menú se cierra.
- **En tu idioma.** El texto del juego en inglés, francés, alemán, español o italiano, según el idioma de la Switch,
  y el nombre de tu perfil de la Switch como nombre del jugador.
- **Shaders guardados entre sesiones**, preparados antes de que empiece el juego, para que los escenarios no den
  tirones después de la primera vez.
- **Tu copia tal como la tengas:** los archivos del disco, una imagen de disco (completa, recortada o dividida en
  partes para una tarjeta FAT32) o un paquete Games on Demand.
- **Se instala desde el teléfono.** La [página del instalador](https://santibros.github.io/Pepperland-NX/) desbloquea el
  port con tu propio juego en tu navegador y te da la carpeta de la tarjeta SD, de la versión más reciente o de una
  anterior, con el icono que prefieras: Sunburst o Flower, los del port, el icono o el arte del panel de tu juego
  (leídos de tu copia, como el propio port) o una imagen tuya.

## Qué necesitas

| | Qué |
|---|---|
| **Consola** | Una Nintendo Switch, Switch OLED o Switch Lite con [Atmosphère](https://github.com/Atmosphere-NX/Atmosphere) y el Homebrew Menu. Usa emuMMC y guarda una copia de tu tarjeta SD. |
| **Juego** | Tu propio *The Beatles: Rock Band* para **Xbox 360**: *The Beatles: Rock Band (World) (En,Fr,De,Es,It)*, ID de título `454108B1`, cuyo `default.xex` tiene el SHA-256 `a47cbafbc7fc81e4e6cc9bd3ce317db5eaa9e57fe46aa5ebe09e153c37ca898b`. La página del instalador y el port lo comprueban. |
| **Teléfono u ordenador** | Un navegador reciente (Android, Windows, macOS, Linux; iPhone y iPad sin probar) para la [página del instalador](https://santibros.github.io/Pepperland-NX/), y una forma de copiar archivos a la tarjeta SD. O un ordenador con Linux (WSL en Windows) para [compilar el port tú mismo](docs/BUILDING.md). |
| **Tarjeta SD** | Espacio para tu juego. FAT32 o exFAT (en FAT32, una imagen de disco de más de 4 GB debe ir dividida, o usa los archivos del disco). |

## Instalación

> [!TIP]
> **¿Nuevo en el homebrew de Switch?** Primero prepara tu consola con firmware personalizado (Atmosphère) y el
> Homebrew Menu: la guía de la comunidad [switch.hacks.guide](https://switch.hacks.guide/) lo explica paso a paso.

1. **Ten tu juego como archivos**: una imagen de tu propio disco, los archivos de él o tu paquete Games on Demand.
2. **Abre la [página del instalador](https://santibros.github.io/Pepperland-NX/)** en tu teléfono u ordenador. Elige tu
   juego (su `default.xex` con `nxeart`, que está a su lado, o la imagen de disco con todas sus partes si está
   dividida), elige el icono (Sunburst, Flower, el icono o el arte del propio juego, o una imagen tuya), deja elegida
   la versión más reciente y descarga **`Pepperland-SD.zip`**. Tu juego no se sube a ningún sitio: la página
   desbloquea el port con él en tu navegador.
3. **Copia a la tarjeta SD.** Descomprime el zip en la raíz de la tarjeta SD (crea `switch/tbrb-nx/`) y pon tu juego
   en `switch/tbrb-nx/game/`:

   | Tu juego como | Qué va en `game/` |
   | --- | --- |
   | Los archivos del disco | `default.xex`, `charnames.zbm` y la carpeta `gen` (también vale una carpeta más abajo) |
   | Una imagen de disco | un `.iso` (una imagen completa del disco o una XISO recortada) |
   | Una imagen dividida | `game.iso.001`, `game.iso.002`, … (como divide 7-Zip un archivo) |
   | Games on Demand | la carpeta `454108B1` (`454108B1/00007000/…`) |

4. **A tocar.** Mantén **R** mientras abres cualquier juego para abrir el Homebrew Menu y elige **Pepperland**. No
   desde el Álbum: ahí no hay memoria suficiente.

La primera vez que aparece un escenario, sus shaders se crean mientras se juega, así que puede dar tirones una vez.
Se guardan, y desde entonces se preparan antes del primer fotograma del juego.

### Actualizar

Crea el zip de la nueva versión en la página del instalador marcando **"Estoy actualizando: conservar mis ajustes"**
y descomprímelo sobre la carpeta anterior. Tu juego, tus ajustes (`tbrb.toml`), tus partidas y los shaders guardados
se conservan.

## Controles

La disposición por defecto ("Gatillos") para guitarra y bajo:

| Switch | Juego |
| --- | --- |
| ZL (o A) | traste verde |
| L (o Y) | traste rojo |
| R | traste amarillo |
| ZR | traste azul |
| B | traste naranja |
| Cruceta arriba / abajo | rasguear (el Rasgueo automático rasguea por ti al pulsar un traste) |
| X o Menos | Overdrive |
| Más | empezar / pausa |
| Stick derecho | palanca de trémolo |

En los menús, **A** elige y **B** vuelve atrás. Cambia la disposición, asigna cada traste y el Overdrive al botón que
quieras, o apaga el Rasgueo automático en **AJUSTES > CONTROLES**. Con el Rasgueo automático apagado, mantén los
trastes y rasguea con la cruceta, como se toca Rock Band con un mando de guitarra.

## Ajustes

**En el juego:** **AJUSTES** en el menú principal, después de OPCIONES. Fotogramas, resolución 3D, brillo, volumen,
idioma, nombre del jugador y **CONTROLES**: botones, asignar botones, Rasgueo automático, **Vibración** (activada o
desactivada) e **Intensidad** (del 20 % al 100 %, 40 % por defecto; al cambiarla da una vibración corta con la nueva
intensidad). Cada elección se guarda en `tbrb.toml` en el acto.

**La vibración** funciona en los Joy-Con (puestos o separados) y en el Pro Controller. Los controles propios de una
Switch Lite no tienen motores de vibración, así que en una Lite hace falta un Pro Controller o unos Joy-Con
emparejados.

**Todos los ajustes:** mantén **L + R** (o **Menos + Más**) y pulsa **cruceta derecha**. Las opciones propias del port
están en **TBRB**: controles, juego, imagen y rendimiento. Todos los ajustes están también en `tbrb.toml`, junto a
`tbrb.nro`, con una nota sobre cada uno.

## Relojes

El port nunca cambia los relojes de la consola. Si las canciones van lentas, súbelos tú con una herramienta de
relojes como sys-clk o hoc-clk (bajo tu propio riesgo):

| | CPU | GPU | Memoria |
|---|---|---|---|
| **Para probar primero** | **1428 MHz** | **614,4 MHz** | **déjala como está** |
| Si no basta | 1581 MHz, luego 1785 MHz | 614,4 MHz | déjala como está |

Nunca subas el reloj de la memoria: en una Switch Lite eso hizo fallar el servicio de relojes del sistema en las
pruebas. Más en [docs/PERFORMANCE.md](docs/PERFORMANCE.md).

## Estado

La 1.0.0 es la primera versión publicada. Se desarrolló en una Switch Lite (Mariko, Atmosphère 1.11.2, firmware
22.5.0), y cada cambio se comprobó también en una versión para PC del mismo port.

- **Se buscan pruebas:** cómo va en tu consola (modelo, en el dock o portátil, los relojes que uses), con los archivos
  más recientes de `switch/tbrb-nx/logs/`, en un [issue](../../issues/new/choose).
- Cómo se siente el HD Rumble en los Joy-Con y el Pro Controller, y la asignación de botones con los Joy-Con
  separados, son nuevos en la 1.0.0: los comentarios son bienvenidos.
- Solo es compatible la edición World de Xbox 360, y solo sin conexión: no hay funciones online.

## Preguntas frecuentes

**¿De dónde saco el juego?** De tu propio disco o de tu propia compra de Games on Demand. Este proyecto no puede
ayudarte a conseguirlo de otra forma.

**La página del instalador dice que mi juego no es el compatible.** El port está hecho para una versión concreta del
programa del juego (`default.xex`, SHA-256 arriba). Otra versión necesitaría su propio port.

**¿Puede el icono ser el del propio juego?** Sí: elige **Icono del juego** o **Arte del juego** en la página del
instalador. Son el icono y el arte del panel de la Xbox 360, leídos de tu propia copia (su archivo `nxeart`, que está
en el disco y junto a `default.xex`), así que el repositorio no contiene arte del juego. O elige una imagen tuya.

**¿Puedo compartir mi `tbrb.nro`?** No: está hecho a partir de tu copia del juego. Indica a la gente la página del
instalador.

**¿Puedo usar un mando de guitarra?** El port está hecho para los controles propios de la Switch (los Joy-Con y el
Pro Controller); otros mandos están sin probar.

## Compilar desde el código

Mira [docs/BUILDING.md](docs/BUILDING.md). Necesitas tu propio `default.xex`; el código traducido se crea en tu
ordenador y se queda ahí. El icono es una opción de compilación: `-DTBRB_ICON=switch/icons/flower.jpg`, el de tu
juego (`tools/game_icon.py` lo crea a partir de tu `nxeart`) o cualquier JPEG propio de 256×256.

## Apoyo

Si te gusta el port, puedes apoyarlo en [Ko-fi](https://ko-fi.com/santibros).

[![Apóyame en Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/santibros)

## Créditos

Pepperland se basa en el trabajo de mucha gente. [NOTICE](NOTICE) enumera todos los proyectos y licencias
implicados, entre ellos:

- el [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) y [Xenia](https://github.com/xenia-project/xenia);
- project8-sw, gh3-nx y nfsmw-nx, los ports de Switch en cuyo renderizador nativo y capa de Horizon se basa este
  port, y F.E.A.R. NX, NFS Carbon NX, Max Payne 3 NX y Gears of War 2 NX;
- [Mesa](https://www.mesa3d.org/) NVK para la Switch (mesa-switch), libnx y devkitPro;
- los ports del juego para Linux y PC (magical-mystery-recomp, thebeatlesrockband-pcport), por lo que descubrieron
  sobre el juego.

## Licencia

GPL-3.0 o posterior (mira [LICENSE](LICENSE)); las partes de terceros conservan sus propias licencias (mira
[NOTICE](NOTICE)).

## Aviso

Pepperland es un proyecto no oficial hecho por fans, sin relación con Harmonix, MTV Games, Apple Corps, Microsoft
ni Nintendo, ni respaldado por ellos. *The Beatles: Rock Band* y los nombres y marcas relacionados pertenecen a sus
dueños. Nintendo Switch es una marca de Nintendo. No se incluye ni se distribuye ningún contenido del juego.
