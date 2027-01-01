PEPPERLAND NX - The Beatles: Rock Band (Xbox 360) for Nintendo Switch
Unofficial homebrew port. https://github.com/SantiBros/Pepperland-NX
(Español más abajo.)

WHAT YOU NEED
  - A Switch with custom firmware (Atmosphere) and the Homebrew Menu.
  - Your own The Beatles: Rock Band for the Xbox 360, World edition (En, Fr, De, Es, It).

INSTALL
  1. This folder goes in switch/tbrb-nx/ on the SD card.
  2. Put your game in switch/tbrb-nx/game/: the extracted files (default.xex and the gen folder), a
     disc image (.iso, or split .iso.001, .iso.002, ...) or the Games on Demand folder (454108B1).
  3. Downloadable content, if you have it: the DLC packages from your Xbox 360 (the 42-character files
     in Content/0000000000000000/454108B1/00000002/, or that whole 454108B1 folder) go in
     switch/tbrb-nx/dlc/.
     Custom songs (packages for the Xbox 360 game) go in switch/tbrb-nx/CustomSongs/.
  4. Hold R while starting any game, and choose Pepperland NX in the Homebrew Menu (not from the Album:
     it doesn't have enough memory).

CONTROLS (the default "Triggers" layout; guitar and bass)
  ZL (or A) green, L (or Y) red, R yellow, ZR blue, B orange. Pressing a fret strums too (Auto Strum,
  Smart by default: it follows the song's chart, a chord strums when all its frets are down).
  D-pad up/down: strum and move in menus. X or Minus: Overdrive. Plus: pause.
  Right stick: whammy. In menus: A selects, B goes back.
  Change any of it in the game: SETTINGS > CONTROLS (Instruments per player, Layout, Button
  Mapping, Auto Strum, Whammy Bar, Vibration).

SETTINGS > CONTROLS > Instruments chooses each of Players 1-4's instrument; changes apply at once,
without restarting. In the band lobby, holding Minus (0.5 s) opens the same list; a short press
still toggles No Fail.

DRUMS (SETTINGS > CONTROLS > Instruments > Player 1-4: Drums)
  Triggers layout: ZL red, L (or Y) yellow, R (or X) blue, ZR (or A) green, B or D-pad down kick.
  Letters layout: A green, B red, X blue, Y yellow, any shoulder button kick.

REAL GUITARS AND DRUMS (Guitar Hero and Rock Band)
  By USB, in the dock or with a USB-C OTG adapter: Xbox 360 instruments (their USB cable, or the Xbox
  360 wireless receiver), PS3 ones and Rock Band's Wii ones (with the USB dongle each came with). Plug
  it in and play; nothing to set. Wireless Xbox 360 instruments don't use Bluetooth: they need the
  receiver.
  By Bluetooth: Guitar Hero's Wii guitars and drums, on a Wii Remote paired through MissionControl with
  the change in the port's repository (tools/missioncontrol). SETTINGS > CONTROLS > Instruments >
  Player 1-4: Wii Guitar, Wii Guitar (Bass) or Wii Drums.
  Tested with simulated instruments only, not real ones yet: please report how yours works.

VOCALS (SETTINGS > CONTROLS > Instruments > Player 1-4: Vocals)
  Plug a headset with a microphone into the 3.5 mm jack. Bluetooth headsets (AirPods...) can't be used
  as a microphone: the Switch's Bluetooth has no microphone audio. SETTINGS > SOUND > Microphone.

THEATER MODE
  In the main menu, under QUICKPLAY: watch a song with nobody playing, the track and HUD hidden.
  Choose a song or a setlist and it plays (no part or difficulty to choose). Only the song plays;
  SETTINGS > THEATER MODE > Gameplay Sounds and Crowd Sounds turn them back on, and Keep Screen On
  keeps the Switch from dimming or sleeping. Leave with +.

SETTINGS
  In the game's main menu, SETTINGS: Performance (frame rate, 3D resolution, CPU cores), Picture
  (brightness, color, sharpness, button prompts), Sound (volume, microphone), Language, Controls
  (instrument, layout, button mapping, Auto Strum, whammy bar, drums layout, vibration), System
  (player name, updates, Discord, DLC, B goes back) and Theater Mode (sounds, crowd, keep screen on). Every setting is also in tbrb.toml, next
  to tbrb.nro, with notes on each. The debug menu, for testing and tuning (live performance,
  threads, renderer, audio, diagnostics, advanced settings): L + R + D-pad right (or Minus + Plus +
  D-pad right). L/R tabs, D-pad rows and values, A choose, Y save, B close. These menus follow the
  language chosen in SETTINGS.

HD RUMBLE
  A light tick when you hit a note, a duller double buzz for a wrong press. Joy-Con and Pro Controller
  only: a Switch Lite's own controls have no rumble motors. Turn it off or change its strength in
  SETTINGS > CONTROLS > Vibration.

UPDATES
  When a newer version is out, the main menu asks whether to install it (or look in SETTINGS > SYSTEM >
  Updates). Yes downloads it from GitHub, unlocks it with your game and installs it; then close the
  game and open it again from the Homebrew Menu to play the new version. Your icon, saves and settings
  stay; the old version stays as tbrb.nro.old. The Switch needs to be online.

FOUR CPU CORES
  From the Homebrew Menu a homebrew gets three CPU cores. Start the game from a Sphaira forwarder
  installed with "CPU Cores: 4" (or with Sphaira's CPU Cores launch option set to 4) and the port runs
  its audio and shader work on the fourth core, leaving cores 0-2 to the game. SETTINGS > SYSTEM >
  CPU Cores: 4 (default) or 3 (core 3 left to the system). Applies at the next start. If the sound
  crackles with four cores, choose 3.

CLOCKS
  The port never changes the console's clocks. For smooth songs, set a clock tool (sys-clk, hoc-clk)
  to CPU 1581 MHz and GPU 614.4 MHz; CPU 1428 MHz runs cooler but the stage may move unevenly, and
  CPU 1785 MHz if 1581 is not enough.
  Never raise the memory clock. Overclocking is at your own risk.

PROBLEMS
  Logs are in switch/tbrb-nx/logs/. Please attach them to an issue on GitHub. Never share the game
  or this tbrb.nro: it is made from your copy of the game.

--------------------------------------------------------------------------------------------------

PEPPERLAND NX - The Beatles: Rock Band (Xbox 360) para Nintendo Switch
Port homebrew no oficial. https://github.com/SantiBros/Pepperland-NX

QUÉ NECESITAS
  - Una Switch con firmware personalizado (Atmosphere) y el Homebrew Menu.
  - Tu propio The Beatles: Rock Band para Xbox 360, edición World (En, Fr, De, Es, It).

INSTALACIÓN
  1. Esta carpeta va en switch/tbrb-nx/ en la tarjeta SD.
  2. Pon tu juego en switch/tbrb-nx/game/: los archivos extraídos (default.xex y la carpeta gen),
     una imagen de disco (.iso, o dividida .iso.001, .iso.002, ...) o la carpeta Games on Demand
     (454108B1).
  3. El contenido descargable, si lo tienes: los paquetes DLC de tu Xbox 360 (los archivos de 42
     caracteres de Content/0000000000000000/454108B1/00000002/, o toda esa carpeta 454108B1) van en
     switch/tbrb-nx/dlc/.
     Las canciones personalizadas (paquetes para el juego de Xbox 360) van en
     switch/tbrb-nx/CustomSongs/.
  4. Mantén R al abrir cualquier juego y elige Pepperland NX en el Homebrew Menu (no desde el Álbum: ahí
     no hay memoria suficiente).

CONTROLES (la disposición "Gatillos" por defecto; guitarra y bajo)
  ZL (o A) verde, L (o Y) rojo, R amarillo, ZR azul, B naranja. Pulsar un traste también rasguea (Rasgueo
  automático, Inteligente por defecto: sigue la partitura, un acorde suena con todos sus trastes). Cruceta arriba/abajo: rasguear y moverse por los menús. X o Menos: Overdrive. Más: pausa.
  Stick derecho: palanca de trémolo. En los menús: A elige, B vuelve atrás.
  Cámbialo en el juego: AJUSTES > CONTROLES (Botones, Asignar botones, Rasgueo automático, Barra de
  vibrato, Vibración).

El instrumento (AJUSTES > CONTROLES > Instrumento) cambia al momento, sin reiniciar.

BATERÍA (AJUSTES > CONTROLES > Instrumento: Batería)
  Esquema Gatillos: ZL rojo, L (o Y) amarillo, R (o X) azul, ZR (o A) verde, B o cruceta abajo pedal.
  Esquema Letras: A verde, B rojo, X azul, Y amarillo, cualquier botón superior pedal.

GUITARRAS Y BATERÍAS REALES (Guitar Hero y Rock Band)
  Por USB, en el dock o con un adaptador USB-C OTG: los instrumentos de Xbox 360 (con su cable USB o el
  receptor inalámbrico de Xbox 360), los de PS3 y los de Rock Band de Wii (con el receptor USB que traía
  cada uno). Conéctalo y toca; no hay nada que ajustar. Los inalámbricos de Xbox 360 no usan Bluetooth:
  necesitan el receptor.
  Por Bluetooth: las guitarras y baterías de Guitar Hero de Wii, en un mando de Wii emparejado con
  MissionControl y el cambio del repositorio del port (tools/missioncontrol). AJUSTES > CONTROLES >
  Instrumento: Guitarra de Wii, Guitarra de Wii (bajo) o Batería de Wii.
  Probado solo con instrumentos simulados, todavía no con reales: cuéntanos cómo va el tuyo.

VOZ (AJUSTES > CONTROLES > Instrumento: Voz)
  Conecta unos auriculares con micrófono al conector de 3,5 mm. Los auriculares Bluetooth (AirPods...)
  no se pueden usar como micrófono: el Bluetooth de la Switch no lleva audio de micrófono.
  AJUSTES > SONIDO > Micrófono.

MODO CINE
  En el menú principal, debajo de JUEGO RÁPIDO: mira una canción sin que nadie toque, con la pista y
  la interfaz ocultas. Elige una canción o una lista y suena (sin parte ni dificultad que elegir). Solo
  suena la canción; AJUSTES > MODO CINE > Sonidos del juego y Sonido del público los vuelven a activar,
  y Pantalla siempre encendida evita que la Switch se atenúe o se duerma. Se sale con +.

AJUSTES
  En el menú principal del juego, AJUSTES: Rendimiento (fotogramas, resolución 3D, núcleos de CPU),
  Imagen (brillo, color, nitidez, botones en pantalla), Sonido (volumen, micrófono), Idioma, Controles
  (instrumento, botones, asignar botones, Rasgueo automático, barra de vibrato, batería, vibración),
  Sistema (nombre del jugador, actualizaciones, Discord, DLC, B para volver) y Modo Cine (sonidos,
  público, pantalla siempre encendida).
  Todos los ajustes están también en tbrb.toml, junto a tbrb.nro, con notas. El menú de depuración,
  para pruebas y ajuste fino (rendimiento en vivo, hilos, renderizador, audio, diagnóstico, ajustes
  avanzados): L + R + cruceta derecha (o Menos + Más + cruceta derecha). L/R pestañas, cruceta filas
  y valores, A elegir, Y guardar, B cerrar. Estos menús siguen el idioma elegido en AJUSTES.

HD RUMBLE
  Un toque suave al acertar una nota y una vibración doble más sorda al fallar. Solo Joy-Con y Pro
  Controller: los controles propios de una Switch Lite no tienen motores de vibración. Apágala o
  cambia su intensidad en AJUSTES > CONTROLES > Vibración.

ACTUALIZACIONES
  Cuando hay una versión nueva, el menú principal pregunta si instalarla (o mira en AJUSTES > SISTEMA >
  Actualizaciones). Sí la descarga de GitHub, la desbloquea con tu juego y la instala; después cierra el
  juego y vuelve a abrirlo desde el Homebrew Menu para jugar la versión nueva. Se conservan tu icono, tus
  partidas y tus ajustes; la versión anterior queda como tbrb.nro.old. La Switch tiene que estar conectada.

CUATRO NÚCLEOS DE CPU
  Desde el Homebrew Menu un homebrew recibe tres núcleos de CPU. Inicia el juego desde un forwarder de
  Sphaira instalado con "CPU Cores: 4" (o con la opción de arranque CPU Cores de Sphaira en 4) y el
  port lleva su trabajo de audio y shaders al cuarto núcleo, dejando los núcleos 0-2 para el juego.
  AJUSTES > RENDIMIENTO > Núcleos de CPU: 4 (por defecto) o 3 (el núcleo 3 queda para el sistema). Se
  aplica al próximo inicio. Nuevo en la 1.1.0 y sin probar en consola: si el sonido chisporrotea con
  cuatro núcleos, elige 3.

RELOJES
  El port nunca cambia los relojes de la consola. Para canciones fluidas, pon una herramienta de
  relojes (sys-clk, hoc-clk) a CPU 1581 MHz y GPU 614,4 MHz; a CPU 1428 MHz calienta menos, pero el
  escenario puede moverse de forma desigual, y CPU 1785 MHz si 1581 no basta.
  Nunca subas el reloj de la memoria. El overclock es bajo tu propio riesgo.

PROBLEMAS
  Los registros están en switch/tbrb-nx/logs/. Adjúntalos a un issue en GitHub. Nunca compartas el
  juego ni este tbrb.nro: está hecho a partir de tu copia del juego.

SUPPORT / APOYO
  The port is free. If you enjoy it, you can support its development at https://ko-fi.com/santibros
  El port es gratis. Si te gusta, puedes apoyar su desarrollo en https://ko-fi.com/santibros
