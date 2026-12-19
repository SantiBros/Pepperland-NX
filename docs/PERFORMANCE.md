# Performance and clock settings

English below, español más abajo.

## The port does not overclock

Since 0.0.25 the port never changes the CPU, GPU or memory clocks, and nothing in its settings turns an
overclock on. It runs at the clocks your console already has. If you want more speed, you can raise
the clocks yourself with a clock tool, as described below. That is optional and at your own risk.

What the port does on its own, at any clock:

- **GPU 460 MHz mode** (TBRB > Performance, on by default). In handheld mode the port asks the system
  for its own 460.8 MHz GPU mode, one Nintendo lets games use. It is not an overclock, and the port
  gives it back when it exits. It is left alone when a clock tool already runs the GPU at 460.8 MHz or
  more. Docked, the system already runs the GPU at 768 MHz.
- **Dynamic 3D resolution** (on by default). When the GPU gets close to its time per frame, the 3D
  picture is drawn at a lower resolution and scaled up; it goes back up when there is room.
- **Venue at the full frame rate** (TBRB > Performance, on by default). The stage and the band are
  redrawn in every frame while the game holds 30 frames a second. When frames really run late, the
  game's own rhythm comes back (15 updates a second). If that keeps happening in a song, the game's
  rhythm stays until the next song, so the animation speed does not keep changing.
  Turn the setting off for the game's rhythm all the time (less work for the CPU and the GPU).
- **Waits that sleep** (since 0.0.27). When the game waits for the GPU, or its network thread waits
  for sockets that never get data, the CPU core sleeps instead of checking over and over. On the PC
  this took the port from 147% of one CPU core to 63% in the same song. It lowers the heat at any
  clock.
- **The game's main thread first** (since 1.1.0, TBRB > Performance > CPU layout, on by default).
  The console profiles show the game's main thread at 88-96% of a core at the system's clocks and
  every other thread far below: that thread is what limits the frame rate and the venue's full
  rate. It used to share its priority with four busy game threads, which the system rotates every
  10 ms. Now it runs before them (the audio and the renderer still come first). **Not measured on a
  console yet.** The debug menu's Threads tab and its Performance card show, live, each thread's
  CPU, the frame times and the venue's full-rate share: with them you can compare Main first,
  Main on core 0 and Game at the clocks you use, and find the lowest clocks that hold a song.
- **A fourth CPU core** (since 1.1.0, SETTINGS > PERFORMANCE > CPU Cores, 4 by default). Started from
  the Homebrew Menu the port gets three cores, as any homebrew. Started with four (a
  [Sphaira](https://github.com/ITotalJustice/sphaira) forwarder installed with CPU Cores: 4, or
  Sphaira's CPU Cores launch option), the port puts its background work on core 3, the system's
  core, as the GTA IV and Prototype Switch ports do: the music and audio threads, the shader
  compiles and the port's small helper threads. Cores 0-2 are left to the game's own threads, the
  main thread above all. They prefer core 3 and may still run elsewhere when the system keeps it
  busy. Set CPU Cores to 3 to leave core 3 to the system. **Not measured on a console yet**: with
  four cores, try a step lower on the CPU clock and watch the debug menu's Performance card.

The log says which clocks the console had when the port started: look for
`clocks: CPU ... MHz, GPU ... MHz at start` in `logs/tbrb_*.log`.

## Clock speeds

| | CPU | GPU | Memory |
|---|---|---|---|
| Handheld, with the port's GPU 460 MHz mode | 1020 MHz | 460.8 MHz | system default |
| Docked, system default | 1020 MHz | 768 MHz | system default |
| **Recommended** (since 1.0.0; measured with 0.0.27) | **1581 MHz** | **614.4 MHz** | **leave at default** |
| Lower, less heat (measured with 0.0.27) | 1428 MHz | 614.4 MHz | leave at default |
| Tested overclock (0.0.26) | 1785 MHz | 614.4 MHz | leave at default |
| Earlier tests (0.0.12 to 0.0.24) | 1785 MHz | 768 MHz | leave at default |

All of these come from one console only: a Switch Lite (the newer "Mariko" chip) on Atmosphère
1.11.2 and firmware 22.5.0. The memory clock was never changed in any test; leave it at its default.

What the 0.0.26 logs say:

- **CPU 1785 MHz, GPU 614.4 MHz:** every song at 30 frames a second, the venue at the full rate in
  98% of its frames, the songs at their real speed. The GPU was busy about two thirds of the time on average, with peaks
  near 100% that dynamic 3D resolution covered. The SoC reached 44.6 °C.
- **The system's own clocks** (CPU 1020 MHz, GPU 460.8 MHz with the port's mode): the game held 30
  frames a second, but the first 10 s of the song ran slow (0.6 of real time, then 1.000) and the
  venue stayed at the game's rhythm for about the first minute, then mostly ran at the full rate.

What the 0.0.27 logs say (the same Switch Lite, about 14 minutes of songs; the time the game was
suspended in the HOME Menu left out):

- **CPU 1581 MHz, GPU 614.4 MHz** (12 minutes): 30 frames a second, the venue at the full rate in 91%
  of its frames, the songs at their real speed. The GPU took about 14 ms of each 33 ms frame.
- **CPU 1428 MHz, GPU 614.4 MHz** (about a minute): still 30 frames a second, but the venue fell back
  to the game's rhythm in about 30% of its frames, switching every few seconds, which shows as uneven
  movement. The CPU is the limit there, not the GPU (the same 14 ms of GPU time per frame).
- The song clock went below 1.000 only while the game was paused (no notes played, silent audio), as
  when the clocks were changed from the overlay. No crash; the log's only errors are harmless (the Xbox
  360 update partition that the port doesn't have, and one system message the port doesn't answer,
  right after coming back from the HOME Menu).

So since 1.0.0 the recommended clocks are **CPU 1581 MHz, GPU 614.4 MHz**, and 1428 MHz is the lower
choice for less heat. 1.0.0 also takes CPU work off every game thread: the game's code is translated
with its condition, count and carry registers kept in ARM registers instead of memory, and the
executable's code is 6% smaller (62.9 MB to 58.8 MB); six busy functions of the main thread that
were compared run 1-22% fewer instructions. That should help most at 1428 MHz, but it is **not
measured on a console yet**. If the venue keeps falling back (`world rate: the full-rate venue did
not fit` in the log), go up one step.

## Setting the clocks with sys-clk or hoc-clk

1. Install a clock tool such as sys-clk or hoc-clk (a sys-clk fork). Follow that tool's own
   instructions.
2. Clock tools pick a profile by the title ID of the running game. The port is homebrew started by
   holding R while starting an installed game, so it runs under **that game's** title ID. Either:
   - make a profile for that host game (and remember it then also applies when you play that game
     normally), or
   - set the clocks from the tool's overlay while the port is running, or
   - use the tool's global profile.
3. Set CPU 1581 MHz and GPU 614.4 MHz (see above). Do not change the memory clock: test build 0.0.13
   raised it, and on a Switch Lite that crashed the system's clock service and froze the console.
4. Start the port and check the `clocks:` line in the log.

Overclocking is at your own risk: the console runs hotter, the battery lasts less, and not every
console is stable at high clocks. The original Switch (the older "Erista" chip) was not tested; stay
within the values your clock tool offers by default for your model. If the game crashes or freezes
only with an overclock, go back to the default clocks before reporting it.

## Other tips

- Close the debug overlay (L + R + D-pad up) while playing; it costs some speed while it is open.
- Status Monitor (with SaltyNX) can show the frame rate without the overlay.
- The first time a venue appears its shaders are compiled while it plays, which can stutter. They
  are saved, and from the next start on they are prepared before the game's first frame.

---

# Rendimiento y ajustes de relojes

## El port no hace overclock

Desde la 0.0.25 el port nunca cambia los relojes de la CPU, la GPU ni la memoria, y ningún ajuste suyo
activa un overclock. Funciona con los relojes que ya tiene la consola. Si quieres más velocidad,
puedes subir los relojes tú mismo con una herramienta de relojes, como se explica abajo. Es opcional y
bajo tu propio riesgo.

Lo que el port hace por su cuenta, con cualquier reloj:

- **GPU 460 MHz mode** (TBRB > Performance, activado por defecto). En modo portátil el port pide al
  sistema su propio modo de GPU a 460,8 MHz, uno que Nintendo permite usar a los juegos. No es un
  overclock, y el port lo devuelve al salir. No lo toca si una herramienta de relojes ya tiene la GPU
  a 460,8 MHz o más. En el dock el sistema ya pone la GPU a 768 MHz.
- **Resolución 3D dinámica** (activada por defecto). Cuando la GPU se acerca a su tiempo por
  fotograma, la imagen 3D se dibuja a menor resolución y se escala; vuelve a subir cuando hay margen.
- **Venue at the full frame rate** (TBRB > Performance, activado por defecto). El escenario y la banda
  se redibujan en cada fotograma mientras el juego mantiene 30 fotogramas por segundo. Cuando los
  fotogramas de verdad se atrasan, vuelve el ritmo propio del juego (15 actualizaciones por segundo).
  Si eso se repite en una canción, el ritmo del juego se mantiene hasta la siguiente canción, para que
  la velocidad de las animaciones no cambie a cada rato. Desactiva el ajuste para
  tener siempre el ritmo del juego (menos trabajo para la CPU y la GPU).
- **Esperas que duermen** (desde la 0.0.27). Cuando el juego espera a la GPU, o su hilo de red espera
  a sockets que nunca reciben datos, el núcleo de la CPU duerme en vez de revisar una y otra vez. En
  el PC esto llevó el port del 147% de un núcleo al 63% en la misma canción. Reduce el calor con
  cualquier reloj.
- **El hilo principal del juego primero** (desde la 1.1.0, TBRB > Performance > Reparto de la CPU,
  activado por defecto). Los perfiles de consola muestran el hilo principal del juego al 88-96 % de
  un núcleo con los relojes del sistema y todos los demás hilos muy por debajo: ese hilo es el que
  limita los fps y la velocidad completa del escenario. Compartía prioridad con cuatro hilos
  ocupados del juego, que el sistema rota cada 10 ms. Ahora va antes que ellos (el audio y el
  renderizador siguen yendo primero). **Todavía sin medir en consola.** La pestaña Hilos del menú de
  depuración y su tarjeta de Rendimiento muestran en vivo la CPU de cada hilo, los tiempos de
  fotograma y la parte del escenario a velocidad completa: con ellos puedes comparar Principal
  primero, Principal en el núcleo 0 y Juego a los relojes que uses, y encontrar los relojes más
  bajos que aguantan una canción.
- **Un cuarto núcleo de CPU** (desde la 1.1.0, AJUSTES > RENDIMIENTO > Núcleos de CPU, 4 por defecto).
  Iniciado desde el Homebrew Menu el port recibe tres núcleos, como cualquier homebrew. Iniciado con
  cuatro (un forwarder de [Sphaira](https://github.com/ITotalJustice/sphaira) instalado con CPU
  Cores: 4, o la opción de arranque CPU Cores de Sphaira), el port pone su trabajo de fondo en el
  núcleo 3, el del sistema, como los ports de GTA IV y Prototype para Switch: los hilos de música y
  audio, la compilación de shaders y los hilos pequeños del port. Los núcleos 0-2 quedan para los
  hilos del juego, sobre todo el principal. Prefieren el núcleo 3 y pueden seguir corriendo en otro
  si el sistema lo tiene ocupado. Pon Núcleos de CPU en 3 para dejarle el núcleo 3 al sistema.
  **Todavía sin medir en consola**: con cuatro núcleos, prueba un escalón menos de reloj de CPU y
  mira la tarjeta de Rendimiento del menú de depuración.

El registro dice qué relojes tenía la consola al arrancar el port: busca
`clocks: CPU ... MHz, GPU ... MHz at start` en `logs/tbrb_*.log`.

## Velocidades de reloj

| | CPU | GPU | Memoria |
|---|---|---|---|
| Portátil, con el modo GPU 460 MHz del port | 1020 MHz | 460,8 MHz | la del sistema |
| En el dock, la del sistema | 1020 MHz | 768 MHz | la del sistema |
| **Recomendado** (desde la 1.0.0; medido con la 0.0.27) | **1581 MHz** | **614,4 MHz** | **no tocarla** |
| Más bajo, menos calor (medido con la 0.0.27) | 1428 MHz | 614,4 MHz | no tocarla |
| Overclock probado (0.0.26) | 1785 MHz | 614,4 MHz | no tocarla |
| Pruebas anteriores (de la 0.0.12 a la 0.0.24) | 1785 MHz | 768 MHz | no tocarla |

Todos vienen de una sola consola: una Switch Lite (el chip más nuevo, "Mariko") con Atmosphère
1.11.2 y firmware 22.5.0. El reloj de la memoria no se cambió en ninguna prueba; déjalo como viene.

Lo que dicen los registros de la 0.0.26:

- **CPU 1785 MHz, GPU 614,4 MHz:** todas las canciones a 30 fotogramas por segundo, el escenario a
  ritmo completo en el 98% de sus fotogramas y las canciones a su velocidad real. La GPU estuvo ocupada de media unos dos tercios
  del tiempo, con picos cerca del 100% que cubrió la resolución 3D dinámica. El SoC llegó a 44,6 °C.
- **Los relojes propios del sistema** (CPU 1020 MHz, GPU 460,8 MHz con el modo del port): el juego
  mantuvo 30 fotogramas por segundo, pero los primeros 10 s de la canción iban lentos (0,6 del tiempo
  real, luego 1,000) y el escenario se quedó al ritmo del juego más o menos el primer minuto; después
  fue casi siempre a ritmo completo.

Lo que dicen los registros de la 0.0.27 (la misma Switch Lite, unos 14 minutos de canciones; sin
contar el tiempo en que el juego estuvo suspendido en el menú HOME):

- **CPU 1581 MHz, GPU 614,4 MHz** (12 minutos): 30 fotogramas por segundo, el escenario a ritmo
  completo en el 91% de sus fotogramas y las canciones a su velocidad real. La GPU tardó unos 14 ms de
  cada fotograma de 33 ms.
- **CPU 1428 MHz, GPU 614,4 MHz** (más o menos un minuto): seguía a 30 fotogramas por segundo, pero el
  escenario volvió al ritmo del juego en cerca del 30% de sus fotogramas, cambiando cada pocos
  segundos, y eso se ve como un movimiento desigual. Ahí el límite es la CPU, no la GPU (los mismos
  14 ms de GPU por fotograma).
- El reloj de la canción bajó de 1,000 solo mientras el juego estaba en pausa (sin notas tocadas y con
  el audio en silencio), como al cambiar los relojes desde el overlay. Ningún cierre; los únicos
  errores del registro son inofensivos (la partición de actualizaciones de Xbox 360, que el port no
  tiene, y un mensaje del sistema que el port no contesta, justo al volver del menú HOME).

Por eso desde la 1.0.0 los relojes recomendados son **CPU 1581 MHz, GPU 614,4 MHz**, y 1428 MHz queda
como opción más baja, con menos calor. La 1.0.0 además quita trabajo de CPU a todos los hilos del
juego: el código del juego se traduce con sus registros de condición, de cuenta y de acarreo en
registros de ARM en lugar de en memoria, y el código del ejecutable es un 6% más pequeño (de 62,9 MB a
58,8 MB); seis funciones muy usadas del hilo principal que se compararon ejecutan entre un 1% y un
22% menos instrucciones. Eso debería ayudar sobre todo a 1428 MHz, pero **todavía no se ha medido en una
consola**. Si el escenario sigue volviendo al ritmo del juego (`world rate: the full-rate venue did
not fit` en el registro), sube un paso.

## Cómo poner los relojes con sys-clk o hoc-clk

1. Instala una herramienta de relojes como sys-clk o hoc-clk (una variante de sys-clk). Sigue las
   instrucciones de esa herramienta.
2. Las herramientas de relojes eligen el perfil por el ID del juego que está corriendo. El port es
   homebrew que se abre manteniendo R al iniciar un juego instalado, así que corre con el ID de **ese
   juego**. Puedes:
   - hacer un perfil para ese juego anfitrión (y recordar que también se aplica cuando juegas ese
     juego normalmente), o
   - poner los relojes desde el overlay de la herramienta mientras el port está abierto, o
   - usar el perfil global de la herramienta.
3. Pon CPU 1581 MHz y GPU 614,4 MHz (ver arriba). No cambies el reloj de la memoria: la versión de
   prueba 0.0.13 lo subía, y en una Switch Lite eso hizo fallar el servicio de relojes del sistema y
   congeló la consola.
4. Abre el port y revisa la línea `clocks:` del registro.

El overclock es bajo tu propio riesgo: la consola se calienta más, la batería dura menos y no todas
las consolas son estables con relojes altos. La Switch original (el chip anterior, "Erista") no se ha
probado; quédate dentro de los valores que tu herramienta ofrece por defecto para tu modelo. Si el
juego se cierra o se congela solo con overclock, vuelve a los relojes normales antes de reportarlo.

## Otros consejos

- Cierra el overlay de depuración (L + R + cruceta arriba) mientras juegas; mientras está abierto
  cuesta algo de velocidad.
- Status Monitor (con SaltyNX) puede mostrar los fotogramas por segundo sin el overlay.
- La primera vez que aparece un escenario, sus shaders se compilan mientras se juega, y puede haber
  tirones. Se guardan, y desde el siguiente arranque se preparan antes del primer fotograma del juego.
