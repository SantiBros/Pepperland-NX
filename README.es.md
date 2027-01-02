<div align="center">

[![English](https://img.shields.io/badge/lang-English-26163f?style=for-the-badge)](README.md)
[![Español](https://img.shields.io/badge/idioma-Espa%C3%B1ol-f57c1f?style=for-the-badge)](README.es.md)

<img src="docs/images/banner.jpg" alt="Pepperland NX: The Beatles: Rock Band para Nintendo Switch, un port homebrew de SantiBros, junto a una captura real del port en una Switch Lite: la banda grabando una canción en un estudio, con la autopista de notas" width="100%">

# Pepperland NX

### The Beatles: Rock Band para Nintendo Switch

**Un port homebrew de [SantiBros](https://github.com/SantiBros)**

**Pepperland NX es un port no oficial para Nintendo Switch de *The Beatles: Rock Band*, el juego musical de Harmonix de 2009, hecho a partir de su versión de Xbox 360.**<br>
El propio código del juego, traducido de antemano para el procesador de la Switch y dibujado por un renderizador Vulkan
nativo. Trae tu propia copia del juego, desbloquea el port con ella en tu navegador (también en el teléfono) y a tocar.

[![Última versión](https://img.shields.io/github/v/release/SantiBros/Pepperland-NX?style=for-the-badge&label=descargar&color=f57c1f&logo=github&logoColor=white)](../../releases)
[![Descargas](https://img.shields.io/github/downloads/SantiBros/Pepperland-NX/total?style=for-the-badge&label=descargas&color=26163f)](../../releases)
![Homebrew de Nintendo Switch](https://img.shields.io/badge/Nintendo%20Switch-homebrew-26163f?style=for-the-badge)
![The Beatles: Rock Band, Xbox 360](https://img.shields.io/badge/juego-The%20Beatles%3A%20Rock%20Band%20(Xbox%20360)-26163f?style=for-the-badge)
![Atmosphère](https://img.shields.io/badge/CFW-Atmosph%C3%A8re-26163f?style=for-the-badge)
[![Licencia: GPL-3.0](https://img.shields.io/badge/licencia-GPL--3.0-26163f?style=for-the-badge)](LICENSE)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-apoya%20el%20port-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white)](https://ko-fi.com/santibros)

**[⬇ Página del instalador](https://santibros.github.io/Pepperland-NX/)** · [Qué es](#qué-es) · [Míralo funcionando](#míralo-funcionando) · [Qué se ha probado](#probado) · [Instalación](#instalación) · [Actualizar](#actualizar) · [Controles](#controles) · [Ajustes](#ajustes) · [Cuatro núcleos](#cuatro-nucleos) · [Relojes recomendados](#relojes) · [Preguntas frecuentes](#preguntas-frecuentes) · [Créditos](#créditos) · [Cambios](CHANGELOG.md)

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/santibros)

</div>

> [!IMPORTANT]
> **No se incluye ningún archivo del juego, ni en este repositorio ni en las versiones publicadas.** Necesitas tu
> propia copia de *The Beatles: Rock Band* para **Xbox 360**. Las versiones publicadas traen el port **bloqueado**:
> solo se abre con el `default.xex` de tu juego, en la [página del instalador](https://santibros.github.io/Pepperland-NX/)
> en tu navegador, o compilándolo tú a partir de tu juego en un ordenador. Por favor, no pidas archivos del juego en
> los issues y nunca los subas a ningún sitio, ni tampoco el `.nro` desbloqueado: contiene código hecho a partir del
> juego.

## Qué es

| | |
|---|---|
| **El port** | Hecho por **[SantiBros](https://github.com/SantiBros)**, sobre los proyectos de los [Créditos](#créditos) |
| **El juego** | *The Beatles: Rock Band* (Harmonix, MTV Games, 2009), el Rock Band hecho con la música de la banda |
| **La versión de la que sale** | La de **Xbox 360**, *The Beatles: Rock Band (World)* en inglés, francés, alemán, español e italiano |
| **Dónde funciona** | En una **Nintendo Switch** con firmware personalizado (Atmosphère), como homebrew desde el Homebrew Menu |
| **Cómo** | El código PowerPC del juego se traduce a ARM64 de antemano con el [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) y se compila para la Switch; sus gráficos pasan por un renderizador Vulkan nativo sobre el driver NVK de Mesa. No se emula nada mientras se juega |
| **Qué necesitas** | Tu propia copia del juego: el port se desbloquea con ella y lee de ella las canciones, los escenarios y el arte |
| **Qué no es** | No es una versión oficial, no tiene relación con Harmonix, MTV Games, Apple Corps, Microsoft ni Nintendo, y no está hecho a partir de las versiones de PlayStation 3 o Wii, que no funcionan con él |

## Míralo funcionando

<table>
  <tr>
    <td width="50%"><img src="docs/images/clips/cavern.webp" alt="Unos segundos de una canción en un club pequeño de paredes de ladrillo: la banda en un escenario bajo, el público delante y las notas bajando por la autopista"></td>
    <td width="50%"><img src="docs/images/clips/studio.webp" alt="Unos segundos de una canción con guitarra: la banda toca en un plató de televisión mientras las notas bajan por la autopista y se aciertan"></td>
  </tr>
  <tr>
    <td align="center"><sub>The Cavern Club (sin sonido; <a href="docs/images/clips/cavern.mp4">MP4</a>)</sub></td>
    <td align="center"><sub>The Ed Sullivan Show (sin sonido; <a href="docs/images/clips/studio.mp4">MP4</a>)</sub></td>
  </tr>
</table>

<table>
  <tr>
    <td colspan="2" align="center"><img src="docs/images/screenshots/ed-sullivan-band.jpg" alt="Los cuatro miembros tocando en el escenario del Ed Sullivan Show, detrás de la autopista de notas de la guitarra" width="100%"></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><sub>The Ed Sullivan Show: la banda completa</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/ed-sullivan-drums.jpg" alt="El batería en su tarima entre las grandes flechas blancas del escenario, notas acertadas con chispas"></td>
    <td width="50%"><img src="docs/images/screenshots/ed-sullivan-vocals.jpg" alt="Un guitarrista cantando en su micrófono, con el bombo con el nombre de la banda detrás"></td>
  </tr>
  <tr>
    <td align="center"><sub>Detrás de la batería en el Ed Sullivan Show</sub></td>
    <td align="center"><sub>Cámaras cercanas a los cantantes</sub></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><img src="docs/images/screenshots/cavern-band.jpg" alt="La banda en el escenario bajo del Cavern Club, bajo los focos, contra la pared de ladrillo y con el público delante" width="100%"></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><sub>The Cavern Club, en Liverpool</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/cavern-front.jpg" alt="Tres guitarristas en la parte delantera del escenario del Cavern, con el batería detrás"></td>
    <td width="50%"><img src="docs/images/screenshots/cavern-guitars.jpg" alt="Un mástil de guitarra y un bajo con forma de violín de cerca en el Cavern, notas acertadas con chispas"></td>
  </tr>
  <tr>
    <td align="center"><sub>En primera fila en el Cavern</sub></td>
    <td align="center"><sub>Guitarra y bajo de cerca</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/cavern-duet.jpg" alt="Dos miembros compartiendo un micrófono en el Cavern"></td>
    <td width="50%"><img src="docs/images/screenshots/cavern-singer.jpg" alt="Un guitarrista cantando en el Cavern, con la pared de ladrillo iluminada detrás"></td>
  </tr>
  <tr>
    <td align="center"><sub>Compartiendo micrófono</sub></td>
    <td align="center"><sub>Una canción junto a la pared de ladrillo</sub></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><img src="docs/images/screenshots/budokan-drums.jpg" alt="El batería delante de un enorme letrero de bombillas sobre un fondo morado, con la autopista de notas delante" width="100%"></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><sub>El escenario del Budokan y su pared de luces</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/abbey-road.jpg" alt="La banda grabando en un estudio: uno al piano de cola, otro con una guitarra acústica y otro a la batería, detrás de la autopista de notas"></td>
    <td width="50%"><img src="docs/images/screenshots/abbey-road-band.jpg" alt="El batería y un guitarrista con camisas de colores vivos en el estudio, con las notas bajando por la autopista"></td>
  </tr>
  <tr>
    <td align="center"><sub>El estudio de grabación de los últimos años</sub></td>
    <td align="center"><sub>Los coloridos últimos años</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/ed-sullivan-guitar.jpg" alt="Un guitarrista de traje, de cerca, con la luz cálida del escenario del Ed Sullivan"></td>
    <td width="50%"><img src="docs/images/screenshots/cavern-close.jpg" alt="Tres miembros muy juntos en el Cavern, cantando una frase a tiempo"></td>
  </tr>
  <tr>
    <td align="center"><sub>Guitarra solista en el Ed Sullivan Show</sub></td>
    <td align="center"><sub>Armonías en el Cavern</sub></td>
  </tr>
</table>

<p align="center"><sub>Todo capturado en una Switch Lite mientras se probaba el port. Las capturas del Budokan y del estudio son de versiones de prueba tempranas, de antes de los arreglos de iluminación.</sub></p>

### Más de la versión 1.2.0

<table>
  <tr>
    <td colspan="2" align="center"><img src="docs/images/screenshots/1.2.0/rooftop-band.jpg" alt="La banda tocando en una azotea de madera al aire libre, con gente mirando detrás y la autopista de notas delante" width="100%"></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><sub>El concierto de la azotea</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/shea-stadium.jpg" alt="Un cantante con guitarra acústica en un estadio enorme de luz azul, notas rojas y azules acertadas con chispas"></td>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/budokan-duet.jpg" alt="Dos miembros compartiendo micrófono ante un letrero de bombillas, con un multiplicador de 4x"></td>
  </tr>
  <tr>
    <td align="center"><sub>Un estadio lleno de fans</sub></td>
    <td align="center"><sub>Armonías en el Budokan</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/cavern-chords.jpg" alt="Dos miembros a cada lado de un micrófono en The Cavern Club, un acorde rojo y amarillo acertado"></td>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/rooftop-drums.jpg" alt="El batería con chaqueta roja en la azotea, notas verdes acertadas con chispas"></td>
  </tr>
  <tr>
    <td align="center"><sub>Acordes en The Cavern Club</sub></td>
    <td align="center"><sub>El batería en la azotea</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/sgt-pepper.jpg" alt="La banda con uniformes de colores en un escenario oscuro, con cortinas de colores iluminadas detrás"></td>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/dreamscape-red.jpg" alt="La banda entre flores rojas gigantes en un lugar de ensueño"></td>
  </tr>
  <tr>
    <td align="center"><sub>Trajes y cortinas de colores</sub></td>
    <td align="center"><sub>Uno de los mundos de ensueño del estudio</sub></td>
  </tr>
</table>

**La parte de batería**, con sus cuatro parches y la barra naranja del pedal:

<table>
  <tr>
    <td colspan="2" align="center"><img src="docs/images/screenshots/1.2.0/drums-track.jpg" alt="La autopista de batería con parches rojo, amarillo, azul y verde, con un batería turquesa detrás" width="100%"></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><sub>La parte de batería en un mundo de ensueño</sub></td>
  </tr>
</table>

**Modo Cine**: la actuación completa sin que nadie toque y sin nada encima de la imagen.

<table>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/theater-galaxy.jpg" alt="Dos miembros tocando entre estrellas rosas y azules, sin autopista de notas ni puntuación"></td>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/theater-singers.jpg" alt="Un cantante de cerca con los demás detrás entre luces doradas, sin nada más en la pantalla"></td>
  </tr>
  <tr>
    <td align="center"><sub>Modo Cine entre las estrellas</sub></td>
    <td align="center"><sub>Todas las cámaras, sin tapar</sub></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><img src="docs/images/screenshots/1.2.0/theater-studio.jpg" alt="Un miembro tocando la guitarra acústica en el estudio, el batería detrás, sin nada más en la pantalla" width="100%"></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><sub>En el estudio</sub></td>
  </tr>
</table>

**Los menús**, con MODO CINE y AJUSTES en el propio menú principal del juego, y los instrumentos de Wii nuevos en la 1.2.0
(las capturas están en inglés; el juego también está en español):

<table>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/menu-main.jpg" alt="El menú principal del juego, con Modo Cine y Ajustes"></td>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/menu-settings.jpg" alt="La lista de AJUSTES: Rendimiento, Imagen, Sonido, Idioma, Controles, Sistema y Modo Cine"></td>
  </tr>
  <tr>
    <td align="center"><sub>El menú principal</sub></td>
    <td align="center"><sub>AJUSTES</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/menu-controls.jpg" alt="La lista de CONTROLES: Instrumento, Botones, Asignar botones, Rasgueo automático, Barra de vibrato, Botones de batería y Vibración"></td>
    <td width="50%"><img src="docs/images/screenshots/1.2.0/menu-instrument.jpg" alt="La lista de INSTRUMENTO: Guitarra, Bajo, Batería, Voz, Guitarra de Wii, Guitarra de Wii (bajo) y Batería de Wii"></td>
  </tr>
  <tr>
    <td align="center"><sub>AJUSTES &gt; CONTROLES</sub></td>
    <td align="center"><sub>AJUSTES &gt; CONTROLES &gt; Instrumento</sub></td>
  </tr>
</table>

<p align="center"><sub>Capturado de la versión de prueba para PC de la 1.2.0, que usa el mismo código del juego y el mismo renderizador, con un jugador simulado acertando las notas.</sub></p>

<a id="probado"></a>

## Qué se ha probado

**El port se ha probado con éxito en hardware original de Nintendo Switch (una Switch Lite) y funciona correctamente.**

**Los instrumentos reales todavía no se han probado.** SantiBros no tiene ninguno. El port está preparado para ellos, y esa
parte solo se comprobó en un PC con instrumentos simulados, así que todavía no se puede asegurar que funcionen los físicos:

| Función | Estado |
| --- | --- |
| El port en hardware original de Nintendo Switch (Switch Lite), jugado con sus propios controles | ✅ Probado con éxito |
| Guitarras, baterías y micrófonos USB de Xbox 360 | 🧪 Preparado, a la espera de pruebas de la comunidad |
| Guitarras, baterías y micrófonos USB de PlayStation 3 | 🧪 Preparado, a la espera de pruebas de la comunidad |
| Guitarras, baterías y micrófonos USB de Nintendo Wii | 🧪 Preparado, a la espera de pruebas de la comunidad |
| Instrumentos de Wii con MissionControl (Bluetooth) | 🧪 Preparado, a la espera de pruebas de la comunidad |

El port no tiene un controlador propio para micrófonos USB: los usa solo si la Switch los ofrece como entrada de audio.

**¿Tienes alguno de estos instrumentos? ¡Puedes ayudar!** 🎸🥁🎤 Pruébalo y cuéntanos cómo te fue, aunque simplemente haya
funcionado: tu ayuda se agradece muchísimo. Si encuentras un error, un problema de conexión, un instrumento que no se
reconoce o cualquier cosa rara, [repórtalo](../../issues/new/choose), por favor, para poder investigarlo y arreglarlo. Di qué
instrumento es, cómo lo conectaste y qué Switch tienes, y adjunta el archivo más reciente de `switch/tbrb-nx/logs/`.

## Características

- **El código real del juego, no un emulador**, traducido a ARM64, compilado para la Switch y dibujado por su GPU con
  un renderizador Vulkan nativo. En la 1.0.0 la traducción guarda más del estado del procesador del juego en los
  registros de la propia Switch: un 6 % menos de código y menos trabajo para la CPU en todos los hilos del juego.
- **30 fotogramas por segundo, con un escenario más fluido que el original.** La banda y el escenario se mueven a 30
  actualizaciones por segundo, donde el juego los mueve 15 veces por segundo, siempre que el fotograma tenga sitio
  para ello (el 91 % de los fotogramas con los [relojes recomendados](#relojes) en una prueba de la 0.0.27 en una
  Switch Lite).
- **Guitarra y bajo con el mando.** Los trastes en los botones superiores y B, Rasgueo automático (pulsa un traste a
  tiempo y la nota suena), palanca de trémolo en el stick derecho, o rasguea tú con la cruceta. En la 1.1.0 el Rasgueo
  automático sigue la partitura de la canción: cada pulsación toca su nota a tiempo, un acorde cuando están todos sus
  trastes, las notas largas se mantienen, y no suena nada que no hayas pulsado.
- **Guitarras y baterías reales** *(nuevo en la 1.2.0)*. Los instrumentos de Guitar Hero y Rock Band de Xbox 360, PS3 y
  Wii: mira en [Guitarras y baterías reales](#instrumentos) cómo se conecta cada uno. Preparado, pero **sin probar
  todavía con instrumentos reales**.
- **Canciones personalizadas** *(nuevo en la 1.2.0)*. Los paquetes hechos para el juego de Xbox 360 van en su propia
  carpeta, `CustomSongs`, leída aparte de las canciones oficiales de `dlc`; **AJUSTES > SISTEMA > Contenido
  descargable** elige unas, otras o ambas.
- **Cambia de instrumento al momento** *(nuevo en la 1.1.0)*. Guitarra, bajo, batería o voz en **AJUSTES > CONTROLES >
  Instrumento** funciona en cuanto lo eliges, sin reiniciar el juego.
- **Batería y voz** *(nuevo en la 1.1.0)*. La batería con botones, como la tocan los mods de mando del juego de PS3
  (parches en los gatillos y botones superiores, el pedal en B), o con las letras. Canta con unos auriculares con
  micrófono en el conector de 3,5 mm: la entrada de audio de la Switch es el micrófono USB del juego, con la detección
  de tono y la Ganancia del micrófono del propio juego.
- **Contenido descargable** *(nuevo en la 1.1.0)*. Copia en la carpeta `dlc` las canciones que compraste para el juego
  en la Xbox 360 y estarán en la lista de canciones, leídas de sus paquetes tal como son.
- **Botones de Switch en las indicaciones del juego** *(nuevo en la 1.1.0)*. La barra de ayuda y cada dibujo de botón
  muestran el botón de Switch que pulsas (B, A, +, -, los botones superiores), con el estilo brillante del juego.
- **Modo Cine (Theater Mode)** *(nuevo en la 1.1.0)*. En el menú principal, debajo de JUEGO RÁPIDO: mira la actuación
  de una canción y escucha su música sin que nadie toque, con la pista de notas y la interfaz ocultas. Por defecto
  solo suena el audio de la propia canción: sin sonidos del juego (Overdrive, rachas, avisos de la pista) y sin
  público. Elige una canción (o una lista) y suena: sin parte ni dificultad que escoger. **AJUSTES > MODO CINE** vuelve
  a activar cada uno por separado (**Sonidos del juego**, **Sonido del público**) y tiene **Pantalla siempre
  encendida**, para que la Switch no atenúe la pantalla ni se duerma durante una canción. Nada queda registrado como
  tocado.
- **Estado en Discord** *(nuevo en la 1.1.0)*. Con Switch Discord Activity, Discord muestra *The Beatles: Rock Band* y
  lo que estás haciendo en vez de "Homebrew" (necesita un pequeño cambio en ese módulo, en `tools/discord/`).
- **Tus propios botones.** En el propio menú del juego, elige un traste (o el Overdrive) y pulsa el botón que quieras
  para él: botones frontales, superiores, gatillos o los lados de la cruceta.
- **HD Rumble.** Un toque suave al acertar una nota y una vibración doble más sorda al fallar, sutil por defecto, con
  su intensidad del 20 % al 100 % o apagada. En los Joy-Con y el Pro Controller.
- **Un menú de Ajustes en el menú principal del juego**, con el estilo del propio juego y en sus cinco idiomas:
  Rendimiento (fotogramas, resolución 3D, núcleos de CPU), Imagen (brillo, color, nitidez, botones en pantalla), Sonido
  (volumen, micrófono), idioma, Controles (instrumento, esquema, asignar botones, Rasgueo automático, barra de vibrato,
  esquema de batería, vibración), Sistema (nombre del jugador con el teclado de la Switch, actualizaciones, estado e
  imagen en Discord, contenido descargable, B para volver) y Modo Cine. Mira [Ajustes](#ajustes).
- **Un menú de depuración con categorías** *(rediseñado en la 1.1.0)*, a partir de los menús de los ports de GTA IV y
  Prototype para Switch, para pruebas y ajuste fino: rendimiento en vivo (fps, tiempos de fotograma con gráfica, tiempo
  de GPU, relojes, memoria) y la CPU de cada hilo, y luego el renderizador, audio, controles finos, juego, diagnóstico y
  todos los ajustes avanzados, con L + R + cruceta derecha. Las opciones del jugador están en AJUSTES. Está en el
  idioma elegido en AJUSTES y cambia con él al momento.
- **El hilo principal del juego primero** *(nuevo en la 1.1.0)*: el hilo que limita los fps ahora va antes que los
  demás hilos del juego. Todavía sin medir en consola; el menú de depuración muestra los números para comparar.
- **Tres o cuatro núcleos de CPU** *(nuevo en la 1.1.0)*. Iniciado con cuatro núcleos (un forwarder de
  [Sphaira](https://github.com/ITotalJustice/sphaira) con CPU Cores: 4), el port lleva su trabajo de audio y shaders al
  cuarto núcleo y deja los otros tres para el juego, como los ports de GTA IV y Prototype para Switch. 4 por defecto;
  elige 3 en **AJUSTES > RENDIMIENTO**. Mira [Cuatro núcleos de CPU](#cuatro-nucleos).
- **Menús sin las funciones online.** Se quitan las partes de Xbox LIVE, las clasificaciones y la Music Store, y el
  resto de cada menú se cierra.
- **En tu idioma.** El texto del juego en inglés, francés, alemán, español o italiano, según el idioma de la Switch, y
  el nombre de tu perfil de la Switch como nombre del jugador.
- **Shaders guardados entre sesiones**, preparados antes de que empiece el juego, para que los escenarios no den
  tirones después de la primera vez.
- **Tu copia tal como la tengas:** los archivos del disco, una imagen de disco (completa, recortada o dividida en
  partes para una tarjeta FAT32) o un paquete Games on Demand.
- **Actualizaciones desde el propio juego.** Poco después de arrancar, el juego pregunta a GitHub si hay una versión
  nueva, y el menú principal te avisa. Di que sí y la descarga de su versión en GitHub, la desbloquea con tu propio
  juego y la instala, conservando tu icono, tus partidas y tus ajustes; abre el juego otra vez y ya es la versión
  nueva. O mira tú mismo en **AJUSTES > SISTEMA > Actualizaciones**.
- **Se instala desde el teléfono.** La [página del instalador](https://santibros.github.io/Pepperland-NX/) desbloquea el
  port con tu propio juego en tu navegador y te da la carpeta de la tarjeta SD, de la versión más reciente o de una
  anterior, con el icono que prefieras: Sunburst o Flower, los del port, el icono o el arte del panel de tu juego
  (leídos de tu copia, como el propio port) o una imagen tuya.

<p align="center">
  <img src="docs/images/icons/sunburst.png" alt="El icono Sunburst: un escenario de televisión de los años 60 con una batería, en blanco y negro" width="150">
  &nbsp;&nbsp;
  <img src="docs/images/icons/flower.png" alt="El icono Flower: un disco de vinilo sobre remolinos psicodélicos con flores" width="150">
</p>
<p align="center"><sub>Los dos iconos del port para el menú HOME, hbmenu y Sphaira: Sunburst y Flower</sub></p>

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
   dividida), elige el icono, deja elegida la versión más reciente y descarga **`Pepperland-NX-SD.zip`**. Tu juego no
   se sube a ningún sitio: la página desbloquea el port con él en tu navegador.
3. **Copia a la tarjeta SD.** Descomprime el zip en la raíz de la tarjeta SD (crea `switch/tbrb-nx/`) y pon tu juego en
   `switch/tbrb-nx/game/`:

   | Tu juego como | Qué va en `game/` |
   | --- | --- |
   | Los archivos del disco | `default.xex`, `charnames.zbm` y la carpeta `gen` (también vale una carpeta más abajo) |
   | Una imagen de disco | un `.iso` (una imagen completa del disco o una XISO recortada) |
   | Una imagen dividida | `game.iso.001`, `game.iso.002`, … (como divide 7-Zip un archivo) |
   | Games on Demand | la carpeta `454108B1` (`454108B1/00007000/…`) |

   El contenido descargable, si lo tienes, va en `switch/tbrb-nx/dlc/`: los paquetes DLC de tu Xbox 360 (los archivos
   de 42 caracteres de `Content/0000000000000000/454108B1/00000002/`, o toda esa carpeta `454108B1`). Las canciones
   personalizadas (paquetes para el juego de Xbox 360) van en `switch/tbrb-nx/CustomSongs/` (si actualizaste desde el
   propio juego, crea tú esa carpeta); las que ya estén en `dlc/`
   siguen funcionando.

4. **A tocar.** Mantén **R** mientras abres cualquier juego para abrir el Homebrew Menu y elige **Pepperland NX**. No
   desde el Álbum: ahí no hay memoria suficiente. Para el cuarto núcleo de CPU, inícialo en cambio desde un forwarder
   de Sphaira: mira [Cuatro núcleos de CPU](#cuatro-nucleos).

La primera vez que aparece un escenario, sus shaders se crean mientras se juega, así que puede dar tirones una vez. Se
guardan, y desde entonces se preparan antes del primer fotograma del juego.

Para que las canciones vayan fluidas, pon los [relojes recomendados](#relojes) con una herramienta de relojes.

## Actualizar

### Desde el propio juego

Desde la 1.0.0, Pepperland NX se actualiza solo desde las [versiones publicadas](../../releases) de este repositorio. La
versión nueva se descarga directamente de su publicación en GitHub (así cuenta como una descarga allí), se desbloquea en
tu Switch con tu propio juego y ocupa el lugar de la anterior. Sin ordenador, sin la página del instalador y sin copiar
archivos.

**Necesitas:** la Switch conectada a internet y unos 70 MB libres en la tarjeta SD.

1. **Abre Pepperland NX** como siempre. Unos 20 segundos después de arrancar, pregunta a GitHub si hay una versión
   nueva.
2. **El menú principal te pregunta.** Si la hay, la próxima vez que estés en el menú principal dice *"¡Ya salió
   Pepperland NX x.y.z! ¿La descargas de GitHub y la instalas ahora? Tus partidas y ajustes se conservan."* Elige
   **Sí**. Con **No** el mensaje se cierra, y puedes instalarla después desde **AJUSTES > SISTEMA > Actualizaciones**.
3. **Espera a la descarga.** El mensaje muestra cuánto lleva, en porcentaje. Deja el juego abierto y la tarjeta SD
   puesta.
4. **Ciérralo y vuelve a abrirlo.** En *"Pepperland NX x.y.z está instalada. ¿Cerrar el juego ahora y volver a abrirlo
   desde el Homebrew Menu para jugarla?"* elige **Sí**: el juego se cierra, como desde el menú HOME. Lo que no hayas
   guardado se pierde, así que termina antes tu canción. Con **No** sigues jugando.
5. **Abre Pepperland NX otra vez** desde el Homebrew Menu (mantén **R** al abrir un juego): ya es la versión nueva.

**Para mirarlo tú,** abre **AJUSTES > SISTEMA** en el menú principal. **Actualizaciones** dice cómo está todo;
selecciónalo para buscar ahora o para instalar una versión que haya encontrado:

| Actualizaciones: | Qué significa |
|---|---|
| Buscar ahora | Todavía no ha buscado: selecciónalo para preguntar a GitHub |
| Buscando... | Está preguntando a GitHub |
| Al día | Tienes la versión más reciente |
| ¡Nueva versión! | Hay una versión nueva: selecciónalo para instalarla |
| Descargando... | Está descargando y desbloqueando la versión nueva |
| Ábrelo de nuevo | La versión nueva está instalada: selecciónalo para cerrar el juego y vuelve a abrirlo |
| Reintentar | El último intento falló (mira abajo): selecciónalo para intentarlo de nuevo |
| No disponibles | El juego no se abrió desde su `.nro` en el Homebrew Menu |

**Buscar al iniciar,** en el mismo menú SISTEMA, activa o desactiva la búsqueda al arrancar (`tbrb_update_check` en
`tbrb.toml`). **Actualizaciones** sigue funcionando aunque esté desactivado.

**Lo que se conserva:** tu juego, tus ajustes (`tbrb.toml`), tus partidas, los shaders guardados, los registros y el
icono que elegiste. La versión que tenías queda a su lado como `tbrb.nro.old`.

**Para volver atrás:** en `switch/tbrb-nx/` en la tarjeta SD, borra `tbrb.nro` y cambia el nombre de `tbrb.nro.old` a
`tbrb.nro`. La página del instalador también crea cualquier versión anterior.

**Si una actualización falla,** no se cambia nada, y el mensaje dice por qué:

| El mensaje | Qué hacer |
|---|---|
| La Switch no está conectada a internet. | Conéctala al wifi (sin el modo avión) y selecciona **Actualizaciones** otra vez. |
| No se pudo conectar con GitHub. | Inténtalo más tarde. Si bloqueas los servidores de Nintendo con DNS (90DNS o un archivo hosts de Atmosphère), deja accesibles `github.com`, `api.github.com` y `release-assets.githubusercontent.com`. |
| La descarga se cortó antes de terminar. | Selecciona **Actualizaciones** para intentarlo de nuevo. Si se repite, las líneas `update:` del registro más reciente en `switch/tbrb-nx/logs/` dicen por qué. |
| No se pudo escribir la nueva versión en la tarjeta SD (¿está llena?). | Libera unos 70 MB en la tarjeta SD e inténtalo de nuevo. |
| No se pudo leer el default.xex de tu juego, así que la nueva versión no se puede desbloquear. | Tu juego tiene que seguir en `switch/tbrb-nx/game/`. |

> [!NOTE]
> El actualizador se probó de principio a fin en la versión para PC del port. La primera actualización real en una
> consola llegará con la primera versión después de la 1.0.0: si no funciona en la tuya, actualiza desde la página del
> instalador y, por favor, abre un [issue](../../issues/new/choose) con tu registro.

### Desde la página del instalador

Crea el zip de la nueva versión en la [página del instalador](https://santibros.github.io/Pepperland-NX/) marcando
**"Estoy actualizando: conservar mis ajustes"** y descomprímelo sobre la carpeta anterior.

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
quieras, o elige cómo funciona el Rasgueo automático en **AJUSTES > CONTROLES**:

- **Inteligente** (por defecto): el port lee la partitura de la canción. Una pulsación toca la nota a la que va, en el
  momento de la nota: si pulsas un poco antes, espera a su nota en vez de contar como fallo. Un acorde suena cuando
  están pulsados todos sus trastes (pueden llegar hasta 90 ms separados, como dos pulgares). Una pulsación que no va a
  ninguna nota no hace nada, así que poner antes el traste siguiente, aunque sigas manteniendo una nota larga, no
  corta la nota larga. Un botón que sigues pulsando de la nota anterior se deja fuera de la siguiente, y el juego nunca
  ve un cambio de traste sin su rasgueo, así que no puede tomar una pulsación o un soltar como un hammer-on o un
  pull-off.
- **Simple**: sin la partitura, como en la versión de prueba de la 1.1.0: cada pulsación espera 40 ms a los otros
  trastes de un acorde.
- **No**: mantén los trastes y rasguea con la cruceta, como se toca Rock Band con un mando de guitarra.

Si calibraste el retardo con la versión de prueba de la 1.1.0, vuelve a calibrar.

**Batería** (AJUSTES > CONTROLES > Instrumento: Batería): con el esquema **Gatillos** (por defecto), ZL rojo, L (o Y)
amarillo, R (o X) azul, ZR (o A) verde, y B o cruceta abajo el pedal; con **Letras**, A verde, B rojo, X azul,
Y amarillo y cualquier botón superior el pedal.

**Voz** (AJUSTES > CONTROLES > Instrumento: Voz, y AJUSTES > SONIDO > Micrófono): conecta unos auriculares con micrófono al conector de 3,5 mm; el mando
se mueve por los menús. Los auriculares Bluetooth (AirPods y similares) no se pueden usar como micrófono: el Bluetooth
de la Switch no lleva el audio de un micrófono. Otras entradas que el sistema ofrezca a las aplicaciones, como un
micrófono USB en el dock, se usan si las lista (sin probar).

<a id="instrumentos"></a>

### Guitarras y baterías reales

| Instrumento | Cómo se conecta | Qué necesita |
| --- | --- | --- |
| Guitarras y baterías de Xbox 360 con cable | USB | El dock, o un adaptador USB-C OTG en portátil |
| Guitarras y baterías inalámbricas de Xbox 360 | USB, con el receptor inalámbrico de Xbox 360 | El receptor. Usan la radio propia de Microsoft, no Bluetooth, así que una Switch no puede emparejarlas |
| Guitarras y baterías de PS3 | USB, con el receptor que traía cada una | El receptor |
| Guitarras y baterías de Rock Band para Wii | USB, con el receptor que traía cada una | El receptor. Tampoco son Bluetooth |
| Guitarras de Guitar Hero y batería de World Tour para Wii | **Bluetooth**, conectadas a un mando de Wii | [MissionControl](https://github.com/ndeadly/MissionControl) con el cambio de [`tools/missioncontrol`](tools/missioncontrol) |

**Por USB** no hay nada que ajustar: conéctala, antes o durante el juego, y toca para el jugador 1 junto a su mando (el
siguiente instrumento, para el jugador 2). Rasguea con la barra; el Rasgueo automático no la toca. La pestaña Controles
del menú de depuración muestra lo que hay conectado. Si tienes sys-con instalado, puede quedarse antes con los
dispositivos de Xbox 360: desactívalo para ellos.

**Por Bluetooth**, empareja el mando de Wii y elige **AJUSTES > CONTROLES > Instrumento: Guitarra de Wii**, **Guitarra de Wii
(bajo)** o **Batería de Wii**.

**Ninguno se ha probado todavía con el instrumento real**, solo con simulados en un PC. Si tienes uno,
[tu prueba ayudaría mucho](#probado). Los
micrófonos por Bluetooth siguen siendo imposibles: la Switch solo envía sonido a los auriculares Bluetooth.

## Ajustes

**En el juego:** **AJUSTES** en el menú principal, después de OPCIONES. Cada lista tiene como mucho siete entradas, las
que caben en el menú del juego:

| AJUSTES | Qué hay dentro |
|---|---|
| **Rendimiento** | **Fotogramas** (Auto: 30 en portátil, 60 en el dock; 30 o 60); **Resolución 3D** (Dinámica, 100 %, 85 %, 75 % o 60 %); **Núcleos de CPU** (4 o 3, mira [Cuatro núcleos de CPU](#cuatro-nucleos)) |
| **Imagen** | **Brillo**; **Color** (natural, vivo o muy vivo); **Nitidez** (no, baja, media o alta); **Botones en pantalla** (Switch o Xbox 360) |
| **Sonido** | **Volumen**; **Micrófono** (auriculares/USB o no) |
| **Idioma** | Auto (el de la Switch) o inglés, francés, alemán, español, italiano |
| **Controles** | **Instrumento** (guitarra, bajo, batería o voz, y la guitarra, el bajo y la batería de Wii para [MissionControl](#instrumentos); al momento); **Botones**; **Asignar botones**; **Rasgueo automático** (Inteligente, Simple o No, mira [Controles](#controles)); **Barra de vibrato** (stick derecho, stick izquierdo o no); **Botones de batería**; **Vibración** (no, o del 20 % al 100 %, 40 % por defecto; al elegirla da una vibración corta con la nueva intensidad) |
| **Sistema** | **Nombre del jugador**; **Actualizaciones** y **Buscar al iniciar** (si el juego busca una versión nueva al arrancar); **Estado en Discord**; **Imagen de Discord**; **Contenido descargable**; **B para volver** (B es "atrás" en los menús; con No, solo Y) |
| **Modo Cine** | **Sonidos del juego** y **Sonido del público** (sí o no, los dos en no por defecto: si el Modo Cine reproduce los sonidos del juego y el público del escenario como en Juego rápido; se aplican al elegir MODO CINE); **Pantalla siempre encendida** (sí por defecto: la Switch no atenúa la pantalla ni se duerme mientras suena una canción) |

Cada elección se guarda en `tbrb.toml` en el acto, cambiando solo su línea. Las que se aplican al próximo inicio lo
dicen.

**La vibración** funciona en los Joy-Con (puestos o separados) y en el Pro Controller. Los controles propios de una
Switch Lite no tienen motores de vibración, así que en una Lite hace falta un Pro Controller o unos Joy-Con emparejados.

**El menú de depuración**, para pruebas y ajuste fino: mantén **L + R** (o **Menos + Más**) y pulsa **cruceta
derecha**. Está en el idioma elegido en AJUSTES, y cambia en cuanto eliges otro. Sus pestañas: Rendimiento (una tarjeta
en vivo con los fps, los tiempos de fotograma y su gráfica, el tiempo de GPU, los relojes y la memoria, y luego el
escenario a velocidad completa, el reparto de la CPU y el ajuste de los cuatro núcleos), Hilos (la CPU de cada hilo,
en vivo), Gráficos (la calidad del renderizador y pruebas), Audio (cómo se alimenta el audio de las canciones y lo que
recibe el micrófono), Controles (ajuste fino), Juego (el DLC encontrado, el estado en Discord, los menús y el aspecto
de este menú), Diagnóstico, Avanzado y Todos los ajustes (guardar, y la lista completa del propio SDK, que sigue en
inglés, donde las opciones del port están en **TBRB**). Las opciones del jugador están en AJUSTES, no aquí. L y R cambian de pestaña, la cruceta se mueve y cambia valores, A elige,
Y guarda, B lo cierra. Mientras está abierto, el juego no recibe tus botones. Su color (naranja, amarillo, rojo, azul,
verde, rosa, blanco o arcoíris) y su fondo se eligen en su pestaña Juego. Todos los ajustes están también en
`tbrb.toml`, junto a `tbrb.nro`, con una nota sobre cada uno.

<table>
  <tr>
    <td width="50%"><img src="docs/images/debug-menu/performance.png" alt="La pestaña Rendimiento del menú de depuración (en inglés): el escenario a velocidad completa y su repliegue (apagado), y CPU y GPU con Audio en el núcleo 3 elegido y su explicación abajo"></td>
    <td width="50%"><img src="docs/images/debug-menu/graphics.png" alt="La pestaña Gráficos del menú de depuración (en inglés): filtrado de texturas, multimuestreo, el reescalador de la escena 3D y su nitidez, el búfer de profundidad y dos interruptores de prueba"></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/debug-menu/controls.png" alt="La pestaña Controles del menú de depuración (en inglés): la ventana de acordes, el límite de acorde del Rasgueo automático Inteligente (elegido, con su explicación), los botones de rasgueo del esquema propio, los instrumentos de varios jugadores y la opción del esquema de Xbox"></td>
    <td width="50%"><img src="docs/images/debug-menu/spanish-blue-theme.png" alt="La misma pestaña Rendimiento en español con el color azul del menú, porque el juego está en español: Audio en el núcleo 3 elegido, con su explicación en español"></td>
  </tr>
</table>

<p align="center"><sub>El menú de depuración (1.1.0), capturado de la versión de prueba para PC del port con sus números en vivo
ocultos: en una Switch la pestaña Rendimiento también tiene la tarjeta en vivo (fps, tiempos de fotograma, tiempo de
GPU, relojes, memoria). Abajo a la derecha: en español, con el color azul.</sub></p>

<a name="cuatro-nucleos"></a>

## Tres o cuatro núcleos de CPU

La CPU de la Switch tiene cuatro núcleos. Un juego recibe tres (0, 1 y 2); el núcleo 3 es del sistema. Un homebrew
iniciado desde el Homebrew Menu (manteniendo **R** sobre un juego) también recibe tres. Iniciado con cuatro, Pepperland NX
1.1.0 usa el cuarto como los ports de GTA IV y Prototype para Switch:

- **Los núcleos 0-2 se quedan para los hilos del propio juego**, como siempre, sobre todo el hilo principal, el que
  limita los fps.
- **El núcleo 3 se lleva el trabajo de fondo del port:** los hilos de música y audio de la canción, el Audio Worker del
  SDK, la compilación de shaders y de pipelines, y los hilos del micrófono, Discord, vibración y actualizaciones. Cada
  uno prefiere el núcleo 3 pero puede seguir corriendo en los otros, así que ninguno puede quedar atascado detrás del
  sistema allí. El XMA Decoder del SDK se queda con el juego (`tbrb_core3_xma` lo mueve también): al port de GTA IV se
  le cortaba el audio con él en el núcleo 3.

**Cómo iniciarlo con cuatro núcleos:** con [Sphaira](https://github.com/ITotalJustice/sphaira), instala un forwarder de
`switch/tbrb-nx/tbrb.nro` con **CPU Cores: 4** e inicia el juego desde él (desde el menú HOME). O, en un Sphaira iniciado
a su vez desde su forwarder, pon la opción de arranque **CPU Cores** del .nro en 4. Los núcleos los da Sphaira; el port
no escribe ningún archivo de arranque propio.

**La opción:** **AJUSTES > RENDIMIENTO > Núcleos de CPU** (`tbrb_cpu_cores` en `tbrb.toml`):

| Núcleos de CPU | Qué hace |
|---|---|
| **4** (por defecto) | Usa el núcleo 3 como arriba siempre que el juego se inició con cuatro núcleos |
| **3** | Todos los hilos en los núcleos 0-2 aunque haya cuatro, con el núcleo 3 para el sistema, como antes de la 1.1.0 |

Se aplica al próximo inicio. Iniciado desde el Homebrew Menu (tres núcleos) los dos son lo mismo. La pestaña
Rendimiento del menú de depuración dice con cuántos núcleos se inició el juego y cuántos usa, la pestaña Hilos los
núcleos de cada hilo, y el log tiene líneas `cpu cores:`.

> [!NOTE]
> Nuevo en la 1.1.0 y **todavía sin probar en consola** (un PC no tiene núcleo 3 que dar). Si cuatro núcleos suben los
> fps o dejan las canciones fluidas con un reloj de CPU más bajo es lo que dirán las primeras pruebas en una Switch. Si
> el sonido chisporrotea con cuatro núcleos, primero desactiva **Audio en el núcleo 3** en el menú de depuración
> (pestaña Rendimiento, `tbrb_core3_audio`): el audio se queda entonces con el juego y solo la compilación de shaders y
> los hilos pequeños usan el núcleo 3. Si no basta, elige **3**, y avísalo en un [issue](../../issues/new/choose) con tu
> log.

<a name="relojes"></a>

## Relojes recomendados (overclock)

Pepperland NX **nunca cambia por sí solo los relojes de la consola**: funciona con los relojes que ya tiene tu Switch.
Se puede jugar así, pero en una Switch Lite con los relojes normales los primeros segundos de cada canción iban lentos,
y el escenario se movía al ritmo propio del juego, 15 actualizaciones por segundo, más o menos el primer minuto. Para
que las canciones vayan fluidas desde la primera nota, sube los relojes tú con una herramienta de relojes como
[sys-clk](https://github.com/retronx-team/sys-clk) o hoc-clk. Es opcional y bajo tu propio riesgo.

| | CPU | GPU | Memoria | |
|---|---|---|---|---|
| **Recomendado** | **1581 MHz** | **614,4 MHz** | **déjala como está** | Medido en una Switch Lite con la versión de prueba 0.0.27, 12 minutos de canciones: 30 fotogramas por segundo, el escenario a ritmo completo en el 91 % de sus fotogramas y las canciones a su velocidad real. La 1.0.0 ejecuta el código del juego con menos instrucciones que la 0.0.27, así que debería sobrarle un poco (todavía sin medir en una consola) |
| Más bajo, menos calor | 1428 MHz | 614,4 MHz | déjala como está | En esa misma prueba de la 0.0.27 las canciones se mantuvieron a 30 fotogramas por segundo, pero el escenario volvió al ritmo propio del juego, 15 actualizaciones por segundo, en cerca del 30 % de sus fotogramas, y eso se ve desigual. Puede que la 1.0.0 vaya mejor aquí; todavía sin medir |
| **Probado y fluido** | 1785 MHz | 614,4 MHz | déjala como está | Medido en una Switch Lite (versión de prueba 0.0.26): todas las canciones a 30 fotogramas por segundo, el escenario a ritmo completo en el 98 % de sus fotogramas y las canciones a su velocidad real. El que más calienta de estos |
| Sin overclock | 1020 MHz | 460,8 MHz | la del sistema | Los relojes propios de la consola, con el modo de GPU a 460,8 MHz en portátil del port: 30 fotogramas por segundo, pero con el inicio lento de arriba |

**Según tu consola:**

- **Switch Lite, Switch OLED y la Switch de 2019** (el chip más nuevo, "Mariko"): los valores de arriba. sys-clk permite
  la GPU a 614 MHz en portátil en estas.
- **En el dock** (Switch y Switch OLED): ahí la GPU ya va a 768 MHz; pon solo la CPU.
- **La Switch original de 2017** (el chip anterior, "Erista"): en portátil, sys-clk deja la GPU a 460 MHz como mucho
  salvo que la consola esté cargando, y el port ya pide 460,8 MHz; pon solo la CPU.
- **Nunca subas el reloj de la memoria.** Una versión de prueba lo subía, y en una Switch Lite eso hizo fallar el
  servicio de relojes del sistema y congeló la consola.

Estos relojes se probaron solo en una Switch Lite, no en el dock ni en el primer modelo de Switch (2017).

### Cómo ponerlos con sys-clk

1. Instala [sys-clk](https://github.com/retronx-team/sys-clk), y su overlay si quieres cambiar los relojes durante una
   partida (el overlay necesita el menú Tesla), siguiendo sus propias instrucciones. Reinicia la consola.
2. Abre Pepperland NX como siempre, manteniendo **R** al abrir un juego. sys-clk elige los relojes por el ID de título
   del juego que está corriendo, y el port corre con el ID de título **del juego en el que mantuviste R** (el juego
   anfitrión).
3. Dale un perfil al juego anfitrión, de una de estas dos formas:
   - **Desde el overlay,** con Pepperland NX abierto: abre el menú Tesla, luego sys-clk, y pon en el perfil de la
     aplicación que está corriendo CPU 1581 y GPU 614 en portátil (CPU 1581 en el dock).
   - **En `/config/sys-clk/config.ini`** en la tarjeta SD, con el ID de título del juego anfitrión como nombre de la
     sección (el overlay de sys-clk lo muestra mientras el port está abierto):

     ```ini
     [0100000000000000]
     handheld_cpu=1581
     handheld_gpu=614
     docked_cpu=1581
     ```

     Pon el ID de título de tu juego anfitrión en lugar de `0100000000000000`. No pongas líneas `_mem`, para que el
     reloj de la memoria se quede como viene.

   El perfil también se aplica cuando juegas al propio juego anfitrión. Elige un juego anfitrión al que no te importe
   eso, o quita el perfil cuando termines.
4. Abre Pepperland NX otra vez. Su registro más reciente (`switch/tbrb-nx/logs/tbrb_*.log`) tiene una línea
   `clocks: CPU ... MHz, GPU ... MHz at start` con los relojes que recibió.

Otras herramientas de relojes, como hoc-clk, funcionan igual: un perfil para el ID de título del juego anfitrión.

### ¿Basta?

- **Fluido:** la canción va a su velocidad normal desde la primera nota, y la banda y el escenario se mueven con
  fluidez.
- **No basta:** los primeros segundos de una canción suenan y bajan lentos, o la banda y el escenario van a saltos. Sube
  la CPU a 1785 MHz. La GPU se queda en 614,4 MHz.
- **¿Quieres menos calor?** Prueba la CPU a 1428 MHz. Si la banda y el escenario se mueven de forma desigual, vuelve a
  1581 MHz.
- **El registro lo dice con exactitud:** `song clock: ... (1.000 of real time)` es una canción a su velocidad real (por
  debajo de 1.000 va lenta), y `world rate: the full-rate venue did not fit` significa que el escenario volvió al ritmo
  propio del juego.
- **Para ver los fotogramas por segundo,** mantén **L + R** (o **Menos + Más**) y pulsa **cruceta arriba**. Ciérralo
  para jugar: mientras está abierto cuesta algo de velocidad.

El overclock hace que la consola se caliente más y que la batería dure menos, y no todas las consolas son estables con
relojes altos. Si el juego se cierra o se congela solo con overclock, vuelve a los relojes normales antes de reportarlo.
Más detalles y mediciones en [docs/PERFORMANCE.md](docs/PERFORMANCE.md).

## Estado

La 1.2.1 arregla que las canciones, o la consola entera, se congelaran con muchas canciones personalizadas o contenido
descargable instalados. Se reprodujo y se comprobó en un PC con el límite de hilos de la Switch y una colección de 97
paquetes; todavía no se ha probado en una consola.

La 1.2.0 añade guitarras y baterías reales y una carpeta para canciones personalizadas, y arregla canciones que no
empezaban, escenarios de canciones anteriores que se quedaban, un cierre en los menús y al cargar, y congelaciones en
las canciones. Se comprobó en una versión para PC del mismo port: los instrumentos, simulados, tocando pasajes enteros
dentro del juego (guitarra en Fácil y Experto, y batería), y la imagen y la carga con listas de hasta siete canciones y
con 70 paquetes instalados. El port se ha probado con éxito en hardware original de Nintendo Switch (una Switch Lite); **los instrumentos
reales todavía no se han probado**. Mira [Qué se ha probado](#probado).

La 1.1.0 añadió DLC, botones de Switch en las indicaciones, batería, voz, Modo Cine, estado en Discord, un menú de
depuración nuevo, el hilo principal primero y el uso de un cuarto núcleo de CPU, y arregla botones no leídos en las
canciones y ajustes perdidos al reiniciar. Sus cambios se
comprobaron en una versión para PC del mismo port. Después se jugó una versión de prueba en una Switch Lite: los cuatro
núcleos, el DLC y el Modo Cine funcionaron allí, y el cierre que encontró en AJUSTES > CONTROLES y los sonidos de más del
Modo Cine están arreglados en esta versión, junto con lo que pidió esa prueba: los acordes, las notas largas y las notas sueltas con el
Rasgueo automático, cambiar de instrumento al momento, la velocidad del escenario en las canciones más pesadas y un Modo
Cine más sencillo (comprobados en la versión de PC y, el Rasgueo automático, contra las partituras de las canciones;
todavía no en consola).
[docs/INSTALL.md](docs/INSTALL.md) dice lo que le falta a cada cambio en consola. La 1.0.0 se desarrolló y probó en una Switch Lite
(Mariko, Atmosphère 1.11.2, firmware 22.5.0) con la CPU con overclock, donde las canciones iban a unos 30 fotogramas por
segundo.

- **Se buscan pruebas:** cómo va en tu consola (modelo, en el dock o portátil, los relojes que uses), con los archivos
  más recientes de `switch/tbrb-nx/logs/`, en un [issue](../../issues/new/choose).
- Nuevo en la 1.1.0 y a la espera de pruebas en consola: el micrófono con unos auriculares reales (y qué entradas
  lista tu Switch, en el log), cómo se siente la batería, los acordes y las notas rápidas con el Rasgueo automático
  Inteligente, cambiar de instrumento sin reiniciar, el Modo Cine en pantalla, los botones de Switch en las
  indicaciones, cómo van las canciones más pesadas (All You Need Is Love) con el escenario a velocidad completa, y cómo
  van las canciones con cuatro núcleos de CPU y con el hilo principal primero.
- El HD Rumble y la asignación de botones con los Joy-Con separados son nuevos en la 1.0.0: los comentarios sobre cómo
  se sienten son bienvenidos.
- Tampoco se ha medido todavía en una consola: el código traducido más rápido de la 1.0.0, el dock, el primer
  modelo de Switch (2017) y una actualización desde el propio juego (la primera llegará con la versión siguiente a la 1.0.0).
- Solo es compatible la edición World de Xbox 360, y solo sin conexión: no hay funciones online.

## Preguntas frecuentes

**¿Qué juego es este?** *The Beatles: Rock Band*, la versión de Xbox 360, en la Nintendo Switch. "Pepperland NX" es el
nombre del port; el juego es de Harmonix.

**¿De dónde saco el juego?** De tu propio disco o de tu propia compra de Games on Demand. Este proyecto no puede
ayudarte a conseguirlo de otra forma.

**La página del instalador dice que mi juego no es el compatible.** El port está hecho para una versión concreta del
programa del juego (`default.xex`, SHA-256 arriba). Otra versión necesitaría su propio port.

**¿Puede el icono ser el del propio juego?** Sí: elige **Icono del juego** o **Arte del juego** en la página del
instalador. Son el icono y el arte del panel de la Xbox 360, leídos de tu propia copia (su archivo `nxeart`, que está
en el disco y junto a `default.xex`), así que el repositorio no contiene arte del juego. O elige una imagen tuya.

**¿Tengo que hacer overclock?** No, se puede jugar con los relojes normales. Pero así el inicio de cada canción va
lento, de modo que para canciones fluidas pon los [relojes recomendados](#relojes): CPU a 1581 MHz y GPU a 614,4 MHz,
sin tocar la memoria.

**¿Cómo actualizo?** Desde el juego: cuando hay una versión nueva el menú principal pregunta, o mira en **AJUSTES >
SISTEMA > Actualizaciones**. Mira [Actualizar](#actualizar).

**¿Puedo compartir mi `tbrb.nro`?** No: está hecho a partir de tu copia del juego. Indica a la gente la página del
instalador.

**¿Puedo usar un mando de guitarra?** El port está preparado para ellos desde la 1.2.0 (mira
[Guitarras y baterías reales](#instrumentos)), pero todavía no se ha probado ninguno real. Si tienes uno,
[pruébalo y cuéntanos](#probado).

**¿Puedo cantar con unos AirPods u otros auriculares Bluetooth?** No. El Bluetooth de la Switch les envía sonido pero no
recibe el audio de su micrófono, en ningún juego, y un homebrew no puede añadirlo. Usa unos auriculares con micrófono
en el conector de 3,5 mm.

**¿Dónde van las canciones DLC?** En `switch/tbrb-nx/dlc/`, como los paquetes de tu Xbox 360. Se leen tal como son.

**¿Usa los cuatro núcleos de la CPU?** Cuando se inicia con cuatro: desde un forwarder de Sphaira instalado con CPU
Cores: 4 (mira [Cuatro núcleos de CPU](#cuatro-nucleos)). Desde el Homebrew Menu todo homebrew recibe tres.

## Compilar desde el código

Mira [docs/BUILDING.md](docs/BUILDING.md). Necesitas tu propio `default.xex`; el código traducido se crea en tu
ordenador y se queda ahí. El icono es una opción de compilación: `-DTBRB_ICON=switch/icons/flower.jpg`, el de tu juego
(`tools/game_icon.py` lo crea a partir de tu `nxeart`) o cualquier JPEG propio de 256×256.

## Más de SantiBros

Otros proyectos homebrew gratuitos para Nintendo Switch del mismo autor:

- 🏎️ **[NFS Most Wanted 2012 (Android)](https://github.com/SantiBros/NFSMostWanted2012-Android-Switch/blob/main/README.es.md)**: las carreras en Fairhaven, con ajustes en el juego, logros y estados guardados
- 🕷️ **[Spider-Man 2 (Xbox, 2004)](https://github.com/SantiBros/SpiderMan2-2004-NX/blob/main/README.es.md)**: balancéate por Nueva York en modo Original o Remaster, con modo foto y logros
- 🃏 **[Compendium](https://github.com/SantiBros/Compendium-NX/blob/main/README.es.md)**: un gestor de mods de Persona 5 Royal que arma el CPK del juego en la consola, sin PC

Todos en [mi perfil de GitHub](https://github.com/SantiBros).

## Apoyo

Si te gusta el port, puedes apoyarlo en [Ko-fi](https://ko-fi.com/santibros).

[![Apóyame en Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/santibros)

## Créditos

**Pepperland NX está hecho por [SantiBros](https://github.com/SantiBros).** Lo que es propio del port: el port en sí y sus
cambios al juego, el trabajo del renderizador nativo para este juego, el menú de Ajustes, el HD Rumble, la página del
instalador y el actualizador del juego (adaptado del port de Spider-Man 2 de SantiBros), y en la 1.1.0 la carga de
DLC, los dibujos de los botones de Switch, la batería y el micrófono, el Modo Cine, el archivo de estado para Discord,
las pestañas y traducciones del menú de depuración y la opción de tres o cuatro núcleos. Cada uno de ellos se apoya en
el trabajo de abajo, y cada fila dice qué salió de dónde, para que nada de otro proyecto se presente como propio del
port. [NOTICE](NOTICE) enumera las licencias y de dónde sale exactamente cada archivo. Gracias a todos los de abajo.

**La base**

| Proyecto | De | Qué usa Pepperland NX de él |
|---|---|---|
| [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) | los desarrolladores de ReXGlue | El recompilador estático que traduce el código del juego, y el runtime de Xbox 360 y el backend Vulkan que van dentro del NRO (BSD-3-Clause). Su gestor de contenido y su lector de paquetes STFS son los que leen los paquetes DLC |
| [Xenia](https://github.com/xenia-project/xenia) | el equipo de Xenia | La investigación y el código de Xbox 360 de los que deriva el ReXGlue SDK, incluido el lector STFS (BSD-3-Clause) |
| [mesa-switch](https://github.com/danfromtico/mesa-switch) | danfromtico | El driver Vulkan NVK de Mesa para la Switch (MIT) |
| [libnx](https://github.com/switchbrew/libnx) y [devkitPro](https://devkitpro.org/) | switchbrew, devkitPro | La biblioteca y las herramientas de homebrew de la Switch (las herramientas se compilan desde sus fuentes, mira [docs/BUILDING.md](docs/BUILDING.md)) |
| [Dear ImGui](https://github.com/ocornut/imgui) | Omar Cornut y colaboradores | Dibuja el menú de depuración y la ventana de shaders (MIT, parte del SDK) |

**Otros ports de Xbox 360 a la Switch**

| Proyecto | De | Qué usa Pepperland NX de él |
|---|---|---|
| [gh3-nx](https://github.com/guillermedev75/gh3-nx) (Guitar Hero III) | guillermedev75 | El port sobre el que se construyó este: el renderizador nativo, el ritmo de fotogramas, la capa de Horizon, la cesión al esperar a la GPU y dos parches del SDK |
| [project8-sw](https://github.com/R-drg/project8-sw) | R-drg | El renderizador nativo y la capa de Horizon que tomó gh3-nx, y la serie de 16 parches del SDK |
| [nfsmw-nx](https://github.com/StevensND/nfsmw-nx) (Need for Speed: Most Wanted) | StevensND | Donde nació el renderizador nativo |
| [F.E.A.R. NX](https://github.com/infriker/fear-nx) | infriker | La subida en cada fotograma de los planos de vídeo del juego |
| [NFS Carbon NX](https://github.com/zofo007/NFS-Carbon-NX) | zofo007 | El rellenado de la cola de audio tras un hueco |
| [nfscarbon-nx](https://github.com/Kaays/nfscarbon-nx) | Kaays | Los spinlocks del juego que duermen tras 64 intentos |
| [Max Payne 3 NX](https://github.com/VasilkovND/mp3-nx) | VasilkovND | Las barreras de ARM para las de PowerPC, y la rampa de gamma |
| [Gears of War 2 NX](https://github.com/VasilkovND/gears2-nx) | VasilkovND | La cesión al esperar a la GPU |
| [BigTheftNX-4](https://github.com/TheGabr0-AI/BigTheftNX-4) (GTA IV) | TheGabr0-AI | *1.1.0:* el aspecto y el manejo del menú de depuración, adaptados de su menú de juego (GPL-3.0); el reparto de la CPU con el hilo principal primero, de sus notas de CPU; y el reparto en cuatro núcleos, de su "núcleo del sistema" (los hilos del juego en los núcleos 0-2, el audio y la compilación de shaders en el núcleo 3, cada máscara de núcleos filtrada en un solo sitio), incluido su hallazgo de que el XMA Decoder cortaba el audio en el núcleo 3. El código de cuatro núcleos de aquí está escrito aparte, siguiendo ese enfoque |
| [blacklight_reswitch](https://github.com/lemasterxar5/blacklight_reswitch) (Prototype) | lemasterxar5 | *1.1.0:* el aspecto y el manejo del menú de depuración, adaptados de su menú de juego (GPL-3.0), y el mismo reparto en cuatro núcleos, activado por defecto con una opción para quitarlo, como la opción Núcleos de CPU de este port |

**Homebrew de Switch con el que funciona el port o del que aprendió**

| Proyecto | De | Qué es para Pepperland NX |
|---|---|---|
| [NetherSX2_nx](https://github.com/NaGaa95/NetherSX2_nx) | NaGaa95 | De donde viene el reparto en cuatro núcleos de los ports de GTA IV y Prototype (MIT): este port lo sigue a través de ellos (solo el enfoque, sin copiar código) |
| [Sphaira](https://github.com/ITotalJustice/sphaira) | ITotalJustice | El lanzador que le da cuatro núcleos al port: sus forwarders instalados con CPU Cores: 4 y su opción de arranque CPU Cores. La documentación del port sigue su aviso de que el núcleo 3 se comparte con los servicios del sistema. En el port no hay código suyo |
| [Switch Discord Activity](https://github.com/saekaze/switch-discord-activity) | saekaze | Muestra el port en Discord (MIT). `tools/discord/` tiene el pequeño cambio del port para que lea el archivo de estado que escribe el port |
| [SaltyNX](https://github.com/masagrator/SaltyNX), [Status Monitor Overlay](https://github.com/masagrator/Status-Monitor-Overlay) y [ReverseNX-RT](https://github.com/masagrator/ReverseNX-RT) | masagrator | Sus formatos de memoria compartida, que sigue la capa del SDK para mostrar los fps del port en Status Monitor y seguir el modo de ReverseNX-RT (solo los formatos, sin copiar código) |
| [nx-hbloader](https://github.com/switchbrew/nx-hbloader) | switchbrew | Cómo se prepara un inicio desde el Homebrew Menu (los tres núcleos que da), como referencia |
| [sys-clk](https://github.com/retronx-team/sys-clk) | retronx-team | La herramienta de relojes con la que se ponen los [relojes recomendados](#relojes) (el port nunca cambia los relojes) |

**Otros ports de este juego**

| Proyecto | De | Qué aprendió Pepperland NX de él |
|---|---|---|
| [Port de The Beatles: Rock Band para PC](https://github.com/mercurialw0rld/thebeatlesrockband-pcport) | mercurialw0rld | Cómo se comportan el rellenado de la música y los hilos de audio, el eje de la palanca de trémolo y la barrera de los hilos de trabajo (datos y enfoque; no se copió código) |
| [magical-mystery-recomp](https://github.com/pedrohenrique505/magical-mystery-recomp) | pedrohenrique505 | La lista de funciones del juego y cómo se comportan sus importaciones de red y de entrada (datos; no se copió código) |

**Y también**

| Proyecto | Para qué se usa |
|---|---|
| [Spider-Man 2 (Xbox) para Nintendo Switch](https://github.com/SantiBros/SpiderMan2-2004-NX) | El port anterior de SantiBros: el modelo de la página del instalador, de las versiones bloqueadas y de esta página, y el actualizador del juego, adaptado del suyo |
| [AMD FidelityFX CAS](https://github.com/GPUOpen-Effects/FidelityFX-CAS) | El filtro de nitidez, escrito aquí a partir de su algoritmo publicado (MIT) |
| [Shrikhand](https://fonts.google.com/specimen/Shrikhand) y [Monoton](https://fonts.google.com/specimen/Monoton) | Las fuentes de los iconos del port y de la página del instalador (SIL Open Font License), de Jonny Pinhorn y Vernon Adams |
| [Fuentes DejaVu](https://dejavu-fonts.github.io/) | Las letras de los dibujos de botones de Switch en las indicaciones del juego (DejaVu Sans Bold, dibujada dentro de los dibujos; licencia libre). Los botones en sí son dibujos propios del port: nada de arte de Nintendo ni de Microsoft |
| Los mods de mando del juego de PlayStation 3 | La idea de tocar la batería con botones (la 1.1.0 sigue cómo la tocan). Los esquemas y el código son propios del port |

El menú de depuración se dibuja con la fuente del sistema de la propia Switch, leída de la consola al ejecutarse (no se
incluye).

Y a **Harmonix** y a **The Beatles**, por el juego.

## Licencia

Pepperland NX © 2026 SantiBros. GPL-3.0 o posterior (mira [LICENSE](LICENSE)); las partes de terceros conservan sus
propias licencias (mira [NOTICE](NOTICE)).

## Aviso

Pepperland NX es un proyecto no oficial hecho por fans, sin relación con Harmonix, MTV Games, Apple Corps, Microsoft ni
Nintendo, ni respaldado por ellos. *The Beatles: Rock Band* y los nombres y marcas relacionados pertenecen a sus
dueños. Nintendo Switch es una marca de Nintendo. No se distribuye ningún contenido del juego: las capturas y el clip de
esta página son capturas del port funcionando, como documentación.
