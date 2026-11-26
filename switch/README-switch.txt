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
  3. Hold R while starting any game, and choose Pepperland NX in the Homebrew Menu (not from the Album:
     it doesn't have enough memory).

CONTROLS (the default "Triggers" layout; guitar and bass)
  ZL (or A) green, L (or Y) red, R yellow, ZR blue, B orange. Pressing a fret strums too (Auto Strum).
  D-pad up/down: strum and move in menus. X or Minus: Overdrive. Plus: pause.
  Right stick: whammy. In menus: A selects, B goes back.
  Change any of it in the game: SETTINGS > CONTROLS (Layout, Button Mapping, Auto Strum, Vibration).

SETTINGS
  In the game's main menu, SETTINGS: frame rate, 3D resolution, brightness, volume, language, player
  name and controls. Every setting is also in tbrb.toml, next to tbrb.nro, with notes on each.
  The full settings overlay: L + R + D-pad right (or Minus + Plus + D-pad right).

HD RUMBLE
  A light tick when you hit a note, a duller double buzz for a wrong press. Joy-Con and Pro Controller
  only: a Switch Lite's own controls have no rumble motors. Turn it off or change its strength in
  SETTINGS > CONTROLS.

UPDATES (from inside the game; the Switch must be online, with about 70 MB free on the SD card)
  1. Start the game. About 20 seconds later it asks GitHub whether a newer version is out.
  2. If there is one, the main menu asks whether to install it: choose Yes.
  3. Wait while it downloads (the message shows the percent). Keep the game open.
  4. "Restart now to play it?": choose Yes, and the game starts again with the new version.
  Or look yourself in SETTINGS > SYSTEM > Updates. SYSTEM > Automatic Updates turns the look at start
  off. Your icon, saves and settings stay; the old version stays as tbrb.nro.old (rename it back to
  tbrb.nro to go back).

RECOMMENDED CLOCKS (overclock)
  The port never changes the console's clocks. It plays at the normal clocks, but songs start slow
  there. For smooth songs, set with a clock tool (sys-clk, hoc-clk):
    Recommended:                 CPU 1428 MHz, GPU 614.4 MHz, memory left at its default
    If a song still starts slow: CPU 1581 MHz, then 1785 MHz (the tested one), GPU 614.4 MHz
  Docked, or on the original 2017 Switch: raise only the CPU.
  The port runs under the title ID of the game you held R on: give that game the profile.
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
  3. Mantén R al abrir cualquier juego y elige Pepperland NX en el Homebrew Menu (no desde el Álbum: ahí
     no hay memoria suficiente).

CONTROLES (la disposición "Gatillos" por defecto; guitarra y bajo)
  ZL (o A) verde, L (o Y) rojo, R amarillo, ZR azul, B naranja. Pulsar un traste también rasguea (Rasgueo
  automático). Cruceta arriba/abajo: rasguear y moverse por los menús. X o Menos: Overdrive. Más: pausa.
  Stick derecho: palanca de trémolo. En los menús: A elige, B vuelve atrás.
  Cámbialo en el juego: AJUSTES > CONTROLES (Botones, Asignar botones, Rasgueo automático, Vibración).

AJUSTES
  En el menú principal del juego, AJUSTES: fotogramas, resolución 3D, brillo, volumen, idioma, nombre
  del jugador y controles. Todos los ajustes están también en tbrb.toml, junto a tbrb.nro, con notas.
  El menú completo de ajustes: L + R + cruceta derecha (o Menos + Más + cruceta derecha).

HD RUMBLE
  Un toque suave al acertar una nota y una vibración doble más sorda al fallar. Solo Joy-Con y Pro
  Controller: los controles propios de una Switch Lite no tienen motores de vibración. Apágala o
  cambia su intensidad en AJUSTES > CONTROLES.

ACTUALIZACIONES (desde el propio juego; la Switch conectada a internet, con unos 70 MB libres en la SD)
  1. Abre el juego. Unos 20 segundos después pregunta a GitHub si hay una versión nueva.
  2. Si la hay, el menú principal pregunta si instalarla: elige Sí.
  3. Espera a que se descargue (el mensaje muestra el porcentaje). Deja el juego abierto.
  4. "¿Reiniciar ahora para jugarla?": elige Sí, y el juego vuelve a abrirse con la versión nueva.
  O míralo tú en AJUSTES > SISTEMA > Actualizaciones. SISTEMA > Buscar al iniciar apaga la búsqueda al
  arrancar. Se conservan tu icono, tus partidas y tus ajustes; la versión anterior queda como
  tbrb.nro.old (cámbiale el nombre a tbrb.nro para volver atrás).

RELOJES RECOMENDADOS (overclock)
  El port nunca cambia los relojes de la consola. Se puede jugar con los relojes normales, pero así las
  canciones empiezan lentas. Para canciones fluidas, pon con una herramienta de relojes (sys-clk, hoc-clk):
    Recomendado:                     CPU 1428 MHz, GPU 614,4 MHz, la memoria como viene
    Si una canción aún empieza lenta: CPU 1581 MHz, luego 1785 MHz (la probada), GPU 614,4 MHz
  En el dock, o en la Switch original de 2017: sube solo la CPU.
  El port corre con el ID de título del juego en el que mantuviste R: dale el perfil a ese juego.
  Nunca subas el reloj de la memoria. El overclock es bajo tu propio riesgo.

PROBLEMAS
  Los registros están en switch/tbrb-nx/logs/. Adjúntalos a un issue en GitHub. Nunca compartas el
  juego ni este tbrb.nro: está hecho a partir de tu copia del juego.
