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

The log says which clocks the console had when the port started: look for
`clocks: CPU ... MHz, GPU ... MHz at start` in `logs/tbrb_*.log`.

## Recommended clocks for 1.0.0

| | CPU | GPU | Memory |
|---|---|---|---|
| **Recommended: the setting to start with** (not measured on a console yet) | **1428 MHz** | **614.4 MHz** | **leave at default** |
| If a song still starts slow | 1581 MHz | 614.4 MHz | leave at default |
| Tested smooth (0.0.26, Switch Lite) | 1785 MHz | 614.4 MHz | leave at default |
| Handheld, no overclock (with the port's GPU 460 MHz mode) | 1020 MHz | 460.8 MHz | system default |
| Docked, no overclock | 1020 MHz | 768 MHz | system default |
| Earlier tests (0.0.12 to 0.0.24) | 1785 MHz | 768 MHz | leave at default |

By console:

- **Switch Lite, Switch OLED and the 2019 Switch** ("Mariko"): the values above. sys-clk allows the
  GPU 614 MHz in handheld on these.
- **Docked** (Switch and Switch OLED): the system already runs the GPU at 768 MHz; raise only the
  CPU. Not tested.
- **The original 2017 Switch** ("Erista"): in handheld, sys-clk caps the GPU at 460 MHz unless the
  console is charging, and the port already asks for 460.8 MHz; raise only the CPU. Not tested.

All of these come from one console only: a Switch Lite (the newer "Mariko" chip) on Atmosphère
1.11.2 and firmware 22.5.0. The memory clock was never changed in any test; leave it at its default.

What the 0.0.26 logs say:

- **CPU 1785 MHz, GPU 614.4 MHz:** every song at 30 frames a second, the venue at the full rate in
  98% of its frames, the songs at their real speed. The GPU was busy about two thirds of the time on average, with peaks
  near 100% that dynamic 3D resolution covered. The SoC reached 44.6 °C.
- **The system's own clocks** (CPU 1020 MHz, GPU 460.8 MHz with the port's mode): the game held 30
  frames a second, but the first 10 s of the song ran slow (0.6 of real time, then 1.000) and the
  venue stayed at the game's rhythm for about the first minute, then mostly ran at the full rate.

0.0.27 takes work off the CPU (above), not off the GPU. That is why the medium setting keeps the
GPU at 614.4 MHz and lowers the CPU. Whether CPU 1428 MHz is enough is **not measured on a console
yet**. If the venue keeps falling back (`world rate: the full-rate venue did not fit` in the log),
try CPU 1581 MHz.

## Setting the clocks with sys-clk or hoc-clk

1. Install a clock tool such as sys-clk or hoc-clk (a sys-clk fork). Follow that tool's own
   instructions.
2. Clock tools pick a profile by the title ID of the running game. The port is homebrew started by
   holding R while starting an installed game, so it runs under **that game's** title ID. Either:
   - make a profile for that host game from the tool's overlay while the port is running (the
     sys-clk overlay shows the running title ID), or
   - write it in sys-clk's `/config/sys-clk/config.ini`, with the host game's title ID as the
     section name and no `_mem` lines:

     ```ini
     [0100000000000000]
     handheld_cpu=1428
     handheld_gpu=614
     docked_cpu=1428
     ```

   - or, in a version of the tool that has one, use its global profile.

   A profile for the host game also applies when you play that game normally.
3. Set CPU 1428 MHz and GPU 614.4 MHz (see above). Do not change the memory clock: test build 0.0.13
   raised it, and on a Switch Lite that crashed the system's clock service and froze the console.
4. Start the port and check the `clocks:` line in the log.

## Is it enough?

- `song clock: ... (1.000 of real time)` lines in the log: the song at its real speed. Below 1.000
  the song runs slow: raise the CPU one step (1581 MHz, then 1785 MHz).
- `world rate: the full-rate venue did not fit`: the stage fell back to the game's own rhythm (15
  updates a second). Also a sign to raise the CPU one step.
- The frame-rate overlay: L + R (or Minus + Plus) and D-pad up. Close it while playing.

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

El registro dice qué relojes tenía la consola al arrancar el port: busca
`clocks: CPU ... MHz, GPU ... MHz at start` en `logs/tbrb_*.log`.

## Relojes recomendados para la 1.0.0

| | CPU | GPU | Memoria |
|---|---|---|---|
| **Recomendado: el ajuste con el que empezar** (todavía sin medir en una consola) | **1428 MHz** | **614,4 MHz** | **no tocarla** |
| Si una canción aún empieza lenta | 1581 MHz | 614,4 MHz | no tocarla |
| Probado y fluido (0.0.26, Switch Lite) | 1785 MHz | 614,4 MHz | no tocarla |
| Portátil, sin overclock (con el modo GPU 460 MHz del port) | 1020 MHz | 460,8 MHz | la del sistema |
| En el dock, sin overclock | 1020 MHz | 768 MHz | la del sistema |
| Pruebas anteriores (de la 0.0.12 a la 0.0.24) | 1785 MHz | 768 MHz | no tocarla |

Según la consola:

- **Switch Lite, Switch OLED y la Switch de 2019** ("Mariko"): los valores de arriba. sys-clk permite
  la GPU a 614 MHz en portátil en estas.
- **En el dock** (Switch y Switch OLED): el sistema ya pone la GPU a 768 MHz; sube solo la CPU. Sin
  probar.
- **La Switch original de 2017** ("Erista"): en portátil, sys-clk limita la GPU a 460 MHz salvo que la
  consola esté cargando, y el port ya pide 460,8 MHz; sube solo la CPU. Sin probar.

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

La 0.0.27 quita trabajo a la CPU (arriba), no a la GPU. Por eso el ajuste medio deja la GPU a
614,4 MHz y baja la CPU. Si CPU 1428 MHz alcanza **todavía no se ha medido en una consola**. Si el
escenario sigue volviendo al ritmo del juego (`world rate: the full-rate venue did not fit` en el
registro), prueba CPU 1581 MHz.

## Cómo poner los relojes con sys-clk o hoc-clk

1. Instala una herramienta de relojes como sys-clk o hoc-clk (una variante de sys-clk). Sigue las
   instrucciones de esa herramienta.
2. Las herramientas de relojes eligen el perfil por el ID del juego que está corriendo. El port es
   homebrew que se abre manteniendo R al iniciar un juego instalado, así que corre con el ID de **ese
   juego**. Puedes:
   - hacer un perfil para ese juego anfitrión desde el overlay de la herramienta mientras el port
     está abierto (el overlay de sys-clk muestra el ID de título que está corriendo), o
   - escribirlo en `/config/sys-clk/config.ini` de sys-clk, con el ID de título del juego anfitrión
     como nombre de la sección y sin líneas `_mem`:

     ```ini
     [0100000000000000]
     handheld_cpu=1428
     handheld_gpu=614
     docked_cpu=1428
     ```

   - o, en una versión de la herramienta que lo tenga, usar su perfil global.

   Un perfil para el juego anfitrión también se aplica cuando juegas ese juego normalmente.
3. Pon CPU 1428 MHz y GPU 614,4 MHz (ver arriba). No cambies el reloj de la memoria: la versión de
   prueba 0.0.13 lo subía, y en una Switch Lite eso hizo fallar el servicio de relojes del sistema y
   congeló la consola.
4. Abre el port y revisa la línea `clocks:` del registro.

## ¿Basta?

- Líneas `song clock: ... (1.000 of real time)` en el registro: la canción a su velocidad real. Por
  debajo de 1.000 la canción va lenta: sube la CPU un paso (1581 MHz, luego 1785 MHz).
- `world rate: the full-rate venue did not fit`: el escenario volvió al ritmo propio del juego (15
  actualizaciones por segundo). También es señal de subir la CPU un paso.
- El overlay de fotogramas: L + R (o Menos + Más) y cruceta arriba. Ciérralo mientras juegas.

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
