// The debug menu's settings in the game's language (tbrb_debug_menu.cpp): each setting's label and
// explanation, and the words of its choices. The setting's own description (tbrb.toml, the SDK's
// full list) stays English; a setting missing here shows that description.
#pragma once

#include <cstring>
#include <string>

#include "tbrb_ui_text.h"

struct TbrbSettingText {
  const char* name;
  TbrbText label;
  TbrbText help;
};

inline const TbrbSettingText kTbrbSettingTexts[] = {
    // Performance
    {"tbrb_full_rate_venue",
     {"Venue at the full frame rate", "Décor à pleine fréquence", "Bühne mit voller Bildrate",
      "Escenario a velocidad completa", "Scenario a frequenza piena"},
     {"The stage and the band are redrawn every frame while the frame rate holds, instead of "
      "every other frame. Off: less GPU work, the venue moves less smoothly.",
      "La scène et le groupe sont redessinés à chaque image tant que la fréquence tient, au lieu "
      "d'une image sur deux. Désactivé : moins de travail GPU, le décor bouge moins fluidement.",
      "Bühne und Band werden jedes Bild neu gezeichnet, solange die Bildrate hält, statt jedes "
      "zweite. Aus: weniger GPU-Arbeit, die Bühne bewegt sich weniger flüssig.",
      "El escenario y la banda se redibujan en cada fotograma mientras la velocidad se mantiene, "
      "en lugar de uno de cada dos. Desactivado: menos trabajo de GPU, el escenario se mueve menos "
      "fluido.",
      "Il palco e la band vengono ridisegnati a ogni fotogramma finché la frequenza regge, invece "
      "che uno sì e uno no. Disattivato: meno lavoro per la GPU, lo scenario si muove meno fluido."}},
    {"tbrb_full_rate_venue_late_ms",
     {"Full-rate venue limit (ms)", "Limite du décor à pleine fréquence (ms)",
      "Grenze der Bühne mit voller Bildrate (ms)", "Límite del escenario a velocidad completa (ms)",
      "Limite dello scenario a frequenza piena (ms)"},
     {"The venue goes back to every other frame for a while when the last 30 frames took longer "
      "than this on average (33.3 ms = 30 frames a second).",
      "Le décor repasse à une image sur deux pendant un moment quand les 30 dernières images ont "
      "pris plus que cela en moyenne (33,3 ms = 30 images par seconde).",
      "Die Bühne kehrt eine Weile zu jedem zweiten Bild zurück, wenn die letzten 30 Bilder im "
      "Schnitt länger dauerten (33,3 ms = 30 Bilder pro Sekunde).",
      "El escenario vuelve a uno de cada dos fotogramas durante un rato cuando los últimos 30 "
      "tardaron más que esto de media (33,3 ms = 30 fotogramas por segundo).",
      "Lo scenario torna a un fotogramma sì e uno no per un po' quando gli ultimi 30 hanno "
      "impiegato in media più di questo (33,3 ms = 30 fotogrammi al secondo)."}},
    {"tbrb_frame_vblanks_handheld",
     {"Frame cap, handheld", "Limite d'images, portable", "Bildlimit, Handheld",
      "Límite de fotogramas, portátil", "Limite fotogrammi, portatile"},
     {"2 = a steady 30 fps, 1 = up to 60 fps (uneven when the game can't keep 60).",
      "2 = 30 i/s stables, 1 = jusqu'à 60 i/s (irrégulier quand le jeu ne tient pas 60).",
      "2 = stabile 30 fps, 1 = bis zu 60 fps (ungleichmäßig, wenn das Spiel 60 nicht hält).",
      "2 = 30 fps estables, 1 = hasta 60 fps (irregular cuando el juego no aguanta 60).",
      "2 = 30 fps stabili, 1 = fino a 60 fps (irregolare quando il gioco non regge i 60)."}},
    {"tbrb_frame_vblanks_docked",
     {"Frame cap, docked", "Limite d'images, sur station", "Bildlimit, TV-Modus",
      "Límite de fotogramas, en base", "Limite fotogrammi, in TV"},
     {"2 = 30 fps, 1 = up to 60 fps.", "2 = 30 i/s, 1 = jusqu'à 60 i/s.",
      "2 = 30 fps, 1 = bis zu 60 fps.", "2 = 30 fps, 1 = hasta 60 fps.",
      "2 = 30 fps, 1 = fino a 60 fps."}},
    {"tbrb_cpu_cores",
     {"CPU cores", "Cœurs CPU", "CPU-Kerne", "Núcleos de CPU", "Core CPU"},
     {"4 (default): started with four cores, core 3 runs the audio and the shader compiles and cores "
      "0-2 stay for the game. 3: every thread on cores 0-2, core 3 left to the system. Next start. "
      "Four cores come from how the game is started (Sphaira's CPU Cores 4).",
      "4 (par défaut) : lancé avec quatre cœurs, le cœur 3 fait l'audio et la compilation des "
      "shaders et les cœurs 0-2 restent au jeu. 3 : tous les threads sur les cœurs 0-2, le cœur 3 "
      "reste au système. Au prochain démarrage. Les quatre cœurs dépendent du lancement (CPU Cores "
      "4 de Sphaira).",
      "4 (Standard): Mit vier Kernen gestartet übernimmt Kern 3 Audio und Shader-Kompilierung, Kerne "
      "0-2 bleiben dem Spiel. 3: alle Threads auf Kernen 0-2, Kern 3 bleibt dem System. Ab dem "
      "nächsten Start. Vier Kerne hängen vom Start ab (Sphairas CPU Cores 4).",
      "4 (por defecto): iniciado con cuatro núcleos, el núcleo 3 lleva el audio y la compilación de "
      "shaders y los núcleos 0-2 quedan para el juego. 3: todos los hilos en los núcleos 0-2, el "
      "núcleo 3 queda para el sistema. Al próximo inicio. Los cuatro núcleos dependen de cómo se "
      "inicia el juego (CPU Cores 4 de Sphaira).",
      "4 (predefinito): avviato con quattro core, il core 3 gestisce l'audio e la compilazione degli "
      "shader e i core 0-2 restano al gioco. 3: tutti i thread sui core 0-2, il core 3 resta al "
      "sistema. Dal prossimo avvio. I quattro core dipendono da come si avvia il gioco (CPU Cores 4 "
      "di Sphaira)."}},
    {"tbrb_core3_audio",
     {"Audio on core 3", "Audio sur le cœur 3", "Audio auf Kern 3", "Audio en el núcleo 3",
      "Audio sul core 3"},
     {"With four cores in use, the song's music and audio threads and the SDK's Audio Worker on core "
      "3. Off: they stay on cores 0-2 and only the shader compiles and the port's small threads use "
      "core 3. Try Off if the sound crackles with four cores. Next start.",
      "Avec quatre cœurs utilisés, les threads de musique et d'audio de la chanson et l'Audio Worker "
      "du SDK sur le cœur 3. Non : ils restent sur les cœurs 0-2 et seuls la compilation des shaders "
      "et les petits threads du portage utilisent le cœur 3. Essayez Non si le son grésille avec "
      "quatre cœurs. Au prochain démarrage.",
      "Mit vier Kernen in Gebrauch die Musik- und Audio-Threads des Songs und den Audio Worker des "
      "SDK auf Kern 3. Aus: Sie bleiben auf Kernen 0-2, und nur die Shader-Kompilierung und die "
      "kleinen Threads der Portierung nutzen Kern 3. Versuchen Sie Aus, wenn der Ton mit vier Kernen "
      "knistert. Ab dem nächsten Start.",
      "Con cuatro núcleos en uso, los hilos de música y audio de la canción y el Audio Worker del SDK "
      "en el núcleo 3. No: se quedan en los núcleos 0-2 y solo la compilación de shaders y los hilos "
      "pequeños del port usan el núcleo 3. Prueba No si el sonido chisporrotea con cuatro núcleos. Al "
      "próximo inicio.",
      "Con quattro core in uso, i thread di musica e audio della canzone e l'Audio Worker dell'SDK "
      "sul core 3. No: restano sui core 0-2 e solo la compilazione degli shader e i piccoli thread "
      "del port usano il core 3. Prova No se l'audio gracchia con quattro core. Dal prossimo avvio."}},
    {"tbrb_core3_xma",
     {"XMA decoder on core 3", "Décodeur XMA sur le cœur 3", "XMA-Decoder auf Kern 3",
      "Decodificador XMA en el núcleo 3", "Decoder XMA sul core 3"},
     {"With four cores in use, the SDK's XMA Decoder thread on core 3 too. Off (default): it stays on "
      "cores 0-2, as the GTA IV port chose after its audio stuttered with it on core 3. Next start.",
      "Avec quatre cœurs utilisés, le thread XMA Decoder du SDK aussi sur le cœur 3. Non (par "
      "défaut) : il reste sur les cœurs 0-2, comme l'a choisi le portage de GTA IV après des coupures "
      "du son avec lui sur le cœur 3. Au prochain démarrage.",
      "Mit vier Kernen in Gebrauch auch den XMA-Decoder-Thread des SDK auf Kern 3. Aus (Standard): "
      "Er bleibt auf Kernen 0-2, wie es die GTA-IV-Portierung wählte, nachdem ihr Ton dort stockte. "
      "Ab dem nächsten Start.",
      "Con cuatro núcleos en uso, el hilo XMA Decoder del SDK también en el núcleo 3. No (por "
      "defecto): se queda en los núcleos 0-2, como eligió el port de GTA IV después de que su audio "
      "se cortara con él en el núcleo 3. Al próximo inicio.",
      "Con quattro core in uso, anche il thread XMA Decoder dell'SDK sul core 3. No (predefinito): "
      "resta sui core 0-2, come ha scelto il port di GTA IV dopo che il suo audio si interrompeva con "
      "lui sul core 3. Dal prossimo avvio."}},
    {"tbrb_cpu_layout",
     {"CPU layout", "Répartition CPU", "CPU-Aufteilung", "Reparto de la CPU", "Ripartizione CPU"},
     {"Main first: the game's main thread, the one that limits the frame rate, runs before the "
      "game's other threads; the audio and the renderer still come first. Main on core 0: the "
      "same, with the main thread on core 0 and, from the next start, the renderer on cores 1-2. "
      "Game: every game thread equal, as before. Compare them in the Threads tab.",
      "Principal d'abord : le thread principal du jeu, celui qui limite la fréquence, passe avant "
      "les autres threads du jeu ; l'audio et le rendu restent prioritaires. Principal sur le "
      "cœur 0 : pareil, avec le thread principal sur le cœur 0 et, au prochain démarrage, le rendu "
      "sur les cœurs 1-2. Jeu : tous les threads égaux, comme avant. Comparez-les dans l'onglet "
      "Threads.",
      "Hauptthread zuerst: Der Hauptthread des Spiels, der die Bildrate begrenzt, läuft vor den "
      "anderen Spiel-Threads; Audio und Renderer kommen weiter zuerst. Hauptthread auf Kern 0: "
      "dasselbe, der Hauptthread auf Kern 0 und ab dem nächsten Start der Renderer auf Kern 1-2. "
      "Spiel: alle Spiel-Threads gleich, wie zuvor. Vergleiche sie im Reiter Threads.",
      "Principal primero: el hilo principal del juego, el que limita los fotogramas, va antes que "
      "los demás hilos del juego; el audio y el renderizador siguen primero. Principal en el "
      "núcleo 0: lo mismo, con el hilo principal en el núcleo 0 y, desde el próximo inicio, el "
      "renderizador en los núcleos 1-2. Juego: todos los hilos iguales, como antes. Compáralos en "
      "la pestaña Hilos.",
      "Principale prima: il thread principale del gioco, quello che limita i fotogrammi, passa "
      "prima degli altri thread del gioco; audio e renderer restano davanti. Principale sul core "
      "0: lo stesso, con il thread principale sul core 0 e, dal prossimo avvio, il renderer sui "
      "core 1-2. Gioco: tutti i thread uguali, come prima. Confrontali nella scheda Thread."}},
    {"tbrb_saltynx",
     {"FPS for console overlays", "FPS pour les overlays", "FPS für Konsolen-Overlays",
      "FPS para overlays de la consola", "FPS per gli overlay della console"},
     {"With SaltyNX installed, Status Monitor and similar overlays show the game's frame rate. "
      "Off by default: it raises a limit every application shares until the console restarts.",
      "Avec SaltyNX installé, Status Monitor et les overlays semblables affichent la fréquence du "
      "jeu. Désactivé par défaut : cela relève une limite partagée par toutes les applications "
      "jusqu'au redémarrage de la console.",
      "Mit installiertem SaltyNX zeigen Status Monitor und ähnliche Overlays die Bildrate des "
      "Spiels. Standardmäßig aus: Es hebt ein Limit an, das alle Anwendungen bis zum Neustart der "
      "Konsole teilen.",
      "Con SaltyNX instalado, Status Monitor y overlays parecidos muestran los fps del juego. "
      "Desactivado por defecto: sube un límite que comparten todas las aplicaciones hasta "
      "reiniciar la consola.",
      "Con SaltyNX installato, Status Monitor e overlay simili mostrano il frame rate del gioco. "
      "Disattivato di default: alza un limite condiviso da tutte le applicazioni fino al riavvio "
      "della console."}},
    {"tbrb_menu_color",
     {"Menu colour", "Couleur du menu", "Menüfarbe", "Color del menú", "Colore del menu"},
     {"The colour of this menu's highlights. Rainbow turns through every colour.",
      "La couleur des éléments mis en valeur de ce menu. Arc-en-ciel passe par toutes les "
      "couleurs.",
      "Die Farbe der Hervorhebungen dieses Menüs. Regenbogen wechselt durch alle Farben.",
      "El color de los resaltados de este menú. Arcoíris pasa por todos los colores.",
      "Il colore degli elementi evidenziati di questo menu. Arcobaleno passa per tutti i "
      "colori."}},
    {"tbrb_menu_opacity",
     {"Menu background (%)", "Fond du menu (%)", "Menühintergrund (%)", "Fondo del menú (%)",
      "Sfondo del menu (%)"},
     {"How opaque this menu's background is, 40 to 100: lower lets the game show through.",
      "Opacité du fond de ce menu, de 40 à 100 : plus bas laisse voir le jeu.",
      "Wie deckend der Hintergrund dieses Menüs ist, 40 bis 100: niedriger lässt das Spiel "
      "durchscheinen.",
      "Lo opaco que es el fondo de este menú, de 40 a 100: más bajo deja ver el juego.",
      "Quanto è opaco lo sfondo di questo menu, da 40 a 100: più basso lascia vedere il gioco."}},
    {"tbrb_switch_gpu_boost",
     {"GPU 460 MHz mode", "Mode GPU 460 MHz", "GPU-Modus 460 MHz", "Modo GPU 460 MHz",
      "Modalità GPU 460 MHz"},
     {"In handheld mode, asks for the system's own 460.8 MHz GPU mode that Nintendo lets games "
      "use. Not an overclock. Docked, the GPU already runs at 768 MHz.",
      "En mode portable, demande le mode GPU 460,8 MHz du système, que Nintendo permet aux jeux. "
      "Ce n'est pas un overclock. Sur station, le GPU tourne déjà à 768 MHz.",
      "Im Handheld-Modus wird der systemeigene GPU-Modus mit 460,8 MHz angefordert, den Nintendo "
      "Spielen erlaubt. Kein Übertakten. Im TV-Modus läuft die GPU schon mit 768 MHz.",
      "En modo portátil, pide el modo de GPU de 460,8 MHz del propio sistema, que Nintendo permite "
      "a los juegos. No es overclock. En la base, la GPU ya va a 768 MHz.",
      "In modalità portatile richiede la modalità GPU a 460,8 MHz del sistema, che Nintendo "
      "consente ai giochi. Non è un overclock. In TV la GPU va già a 768 MHz."}},
    {"tbrb_native_scene_dynamic",
     {"Dynamic 3D resolution", "Résolution 3D dynamique", "Dynamische 3D-Auflösung",
      "Resolución 3D dinámica", "Risoluzione 3D dinamica"},
     {"Lowers the venue's resolution while the GPU can't keep the frame rate and raises it again "
      "when there is room. The notes and the HUD stay sharp.",
      "Baisse la résolution du décor quand le GPU ne tient pas la fréquence et la remonte quand il "
      "y a de la marge. Les notes et l'interface restent nettes.",
      "Senkt die Auflösung der Bühne, wenn die GPU die Bildrate nicht hält, und hebt sie wieder, "
      "wenn Luft ist. Noten und HUD bleiben scharf.",
      "Baja la resolución del escenario cuando la GPU no aguanta la velocidad y la vuelve a subir "
      "cuando hay margen. Las notas y la interfaz siguen nítidas.",
      "Abbassa la risoluzione dello scenario quando la GPU non regge la frequenza e la rialza "
      "quando c'è margine. Le note e l'interfaccia restano nitide."}},
    {"tbrb_native_scene_scale",
     {"3D resolution", "Résolution 3D", "3D-Auflösung", "Resolución 3D", "Risoluzione 3D"},
     {"Size of the 3D scene under the full-resolution notes and HUD (0.25 to 1). 1.0 = full "
      "1280x720; lower is faster and softer.",
      "Taille de la scène 3D sous les notes et l'interface en pleine résolution (0,25 à 1). "
      "1,0 = 1280x720 complet ; plus bas est plus rapide et plus flou.",
      "Größe der 3D-Szene unter Noten und HUD in voller Auflösung (0,25 bis 1). 1,0 = volle "
      "1280x720; niedriger ist schneller und weicher.",
      "Tamaño de la escena 3D bajo las notas y la interfaz a resolución completa (0,25 a 1). "
      "1,0 = 1280x720 completo; más bajo es más rápido y más suave.",
      "Dimensione della scena 3D sotto note e interfaccia a piena risoluzione (da 0,25 a 1). "
      "1,0 = 1280x720 pieno; più basso è più veloce e più morbido."}},
    {"tbrb_precompile_shaders",
     {"Precompile shaders before the game starts", "Précompiler les shaders au démarrage",
      "Shader vor dem Spielstart vorkompilieren", "Precompilar shaders al iniciar",
      "Precompilare gli shader all'avvio"},
     {"Shaders the game has used before are compiled before its first frame, so songs don't "
      "stutter. The start takes longer (about 10 to 30 seconds). Off: they are compiled in the "
      "background during the logos.",
      "Les shaders déjà utilisés par le jeu sont compilés avant sa première image, pour que les "
      "chansons ne saccadent pas. Le démarrage est plus long (10 à 30 secondes environ). "
      "Désactivé : ils sont compilés en arrière-plan pendant les logos.",
      "Bereits verwendete Shader werden vor dem ersten Bild kompiliert, damit Songs nicht ruckeln. "
      "Der Start dauert länger (etwa 10 bis 30 Sekunden). Aus: Sie werden während der Logos im "
      "Hintergrund kompiliert.",
      "Los shaders que el juego ya usó se compilan antes de su primer fotograma, para que las "
      "canciones no den tirones. El inicio tarda más (unos 10 a 30 segundos). Desactivado: se "
      "compilan en segundo plano durante los logos.",
      "Gli shader già usati dal gioco vengono compilati prima del primo fotogramma, così i brani "
      "non scattano. L'avvio richiede di più (circa 10-30 secondi). Disattivato: vengono "
      "compilati in background durante i loghi."}},
    {"tbrb_native_async_pipelines",
     {"Compile shaders in background", "Compiler les shaders en arrière-plan",
      "Shader im Hintergrund kompilieren", "Compilar shaders en segundo plano",
      "Compilare gli shader in background"},
     {"New shaders are compiled on worker threads instead of freezing the game for a moment the "
      "first time a venue appears.",
      "Les nouveaux shaders sont compilés sur des threads à part au lieu de figer le jeu un "
      "instant la première fois qu'un décor apparaît.",
      "Neue Shader werden in eigenen Threads kompiliert, statt das Spiel beim ersten Auftauchen "
      "einer Bühne kurz einzufrieren.",
      "Los shaders nuevos se compilan en hilos aparte en lugar de congelar el juego un momento la "
      "primera vez que aparece un escenario.",
      "I nuovi shader vengono compilati su thread separati invece di bloccare il gioco per un "
      "attimo la prima volta che appare uno scenario."}},
    {"tbrb_native_msaa_as_samples",
     {"Anti-aliasing (slower)", "Anticrénelage (plus lent)", "Kantenglättung (langsamer)",
      "Antialiasing (más lento)", "Antialiasing (più lento)"},
     {"Smoother edges, but the 3D scene is shaded twice. Off: about half the GPU work on the "
      "scene.",
      "Des contours plus lisses, mais la scène 3D est calculée deux fois. Désactivé : environ "
      "moitié moins de travail GPU sur la scène.",
      "Glattere Kanten, aber die 3D-Szene wird doppelt schattiert. Aus: etwa die Hälfte der "
      "GPU-Arbeit für die Szene.",
      "Bordes más suaves, pero la escena 3D se sombrea dos veces. Desactivado: más o menos la "
      "mitad de trabajo de GPU en la escena.",
      "Bordi più morbidi, ma la scena 3D viene ombreggiata due volte. Disattivato: circa metà del "
      "lavoro della GPU sulla scena."}},
    {"tbrb_native_gpu_profile",
     {"GPU timing log", "Journal des temps GPU", "GPU-Zeitprotokoll", "Registro de tiempos de GPU",
      "Log dei tempi GPU"},
     {"Writes the GPU time of each render pass to the log, measured on one frame in 16, for bug "
      "reports.",
      "Écrit dans le journal le temps GPU de chaque passe de rendu, mesuré sur une image sur 16, "
      "pour les rapports de bug.",
      "Schreibt die GPU-Zeit jedes Render-Durchgangs ins Protokoll, gemessen an einem von 16 "
      "Bildern, für Fehlerberichte.",
      "Escribe en el registro el tiempo de GPU de cada pasada de render, medido en uno de cada 16 "
      "fotogramas, para informes de errores.",
      "Scrive nel log il tempo GPU di ogni passata di rendering, misurato su un fotogramma ogni "
      "16, per le segnalazioni di bug."}},

    // Graphics
    {"tbrb_display_gamma",
     {"Gamma", "Gamma", "Gamma", "Gamma", "Gamma"},
     {"1.0 = as the game outputs it. Higher darkens mid-tones and shadows; lower lightens them. "
      "The game was made for TVs, which show it darker than the Switch screen.",
      "1,0 = tel que le jeu le produit. Plus haut assombrit les tons moyens et les ombres ; plus "
      "bas les éclaircit. Le jeu a été fait pour des téléviseurs, plus sombres que l'écran de la "
      "Switch.",
      "1,0 = wie das Spiel es ausgibt. Höher dunkelt Mitteltöne und Schatten ab, niedriger hellt "
      "sie auf. Das Spiel wurde für Fernseher gemacht, die es dunkler zeigen als der "
      "Switch-Bildschirm.",
      "1,0 = como lo saca el juego. Más alto oscurece los tonos medios y las sombras; más bajo los "
      "aclara. El juego se hizo para televisores, que lo muestran más oscuro que la pantalla de la "
      "Switch.",
      "1,0 = come lo produce il gioco. Più alto scurisce mezzitoni e ombre, più basso li schiarisce. "
      "Il gioco è stato fatto per i televisori, che lo mostrano più scuro dello schermo della "
      "Switch."}},
    {"tbrb_display_saturation",
     {"Colour saturation", "Saturation des couleurs", "Farbsättigung", "Saturación del color",
      "Saturazione del colore"},
     {"1.0 = as the game outputs it; higher gives stronger colours.",
      "1,0 = tel que le jeu le produit ; plus haut donne des couleurs plus vives.",
      "1,0 = wie das Spiel es ausgibt; höher ergibt kräftigere Farben.",
      "1,0 = como lo saca el juego; más alto da colores más intensos.",
      "1,0 = come lo produce il gioco; più alto dà colori più intensi."}},
    {"tbrb_display_sharpness",
     {"Sharpness", "Netteté", "Schärfe", "Nitidez", "Nitidezza"},
     {"Sharpening of the final picture (AMD CAS): 0 = off, 1 = strongest.",
      "Accentuation de l'image finale (AMD CAS) : 0 = désactivée, 1 = maximale.",
      "Nachschärfen des fertigen Bildes (AMD CAS): 0 = aus, 1 = am stärksten.",
      "Enfoque de la imagen final (AMD CAS): 0 = desactivado, 1 = máximo.",
      "Nitidezza dell'immagine finale (AMD CAS): 0 = disattivata, 1 = massima."}},
    {"tbrb_native_max_anisotropy",
     {"Texture filtering", "Filtrage des textures", "Texturfilterung", "Filtrado de texturas",
      "Filtro delle texture"},
     {"Anisotropic filtering (1 = off, up to 16): sharper floors and note highway at an angle, "
      "at some GPU cost.",
      "Filtrage anisotrope (1 = désactivé, jusqu'à 16) : sols et autoroute de notes plus nets en "
      "biais, avec un coût GPU.",
      "Anisotrope Filterung (1 = aus, bis 16): schärfere Böden und Notenbahn im Winkel, kostet "
      "etwas GPU.",
      "Filtrado anisótropo (1 = desactivado, hasta 16): suelos y autopista de notas más nítidos en "
      "ángulo, con algo de coste de GPU.",
      "Filtro anisotropico (1 = disattivato, fino a 16): pavimenti e autostrada delle note più "
      "nitidi in obliquo, con un costo per la GPU."}},
    {"tbrb_native_msaa",
     {"Multisampling", "Multiéchantillonnage", "Multisampling", "Multimuestreo",
      "Multicampionamento"},
     {"Draws with the multisampling the game asks for. Off (default) costs the GPU much less "
      "memory bandwidth.",
      "Dessine avec le multiéchantillonnage demandé par le jeu. Désactivé (par défaut) coûte "
      "beaucoup moins de bande passante mémoire au GPU.",
      "Zeichnet mit dem Multisampling, das das Spiel verlangt. Aus (Standard) kostet die GPU viel "
      "weniger Speicherbandbreite.",
      "Dibuja con el multimuestreo que pide el juego. Desactivado (por defecto) le cuesta a la GPU "
      "mucho menos ancho de banda de memoria.",
      "Disegna con il multicampionamento richiesto dal gioco. Disattivato (predefinito) costa alla "
      "GPU molta meno banda di memoria."}},
    {"tbrb_native_scene_upscale",
     {"3D scene upscaler", "Agrandissement de la scène 3D", "Hochskalierung der 3D-Szene",
      "Escalado de la escena 3D", "Upscaling della scena 3D"},
     {"How the smaller 3D scene is enlarged: linear, cas (sharpened) or fsr1 (edge-adaptive). "
      "Only when the 3D resolution is below 1.",
      "Comment la scène 3D réduite est agrandie : linear, cas (accentué) ou fsr1 (adapté aux "
      "contours). Seulement quand la résolution 3D est inférieure à 1.",
      "Wie die kleinere 3D-Szene vergrößert wird: linear, cas (geschärft) oder fsr1 "
      "(kantenadaptiv). Nur bei einer 3D-Auflösung unter 1.",
      "Cómo se agranda la escena 3D reducida: linear, cas (enfocado) o fsr1 (adaptado a los "
      "bordes). Solo cuando la resolución 3D es menor que 1.",
      "Come viene ingrandita la scena 3D ridotta: linear, cas (più nitido) o fsr1 (adattivo sui "
      "bordi). Solo con risoluzione 3D inferiore a 1."}},
    {"tbrb_native_scene_cas",
     {"Sharpen the enlarged scene", "Accentuer la scène agrandie", "Vergrößerte Szene schärfen",
      "Enfocar la escena agrandada", "Rendere nitida la scena ingrandita"},
     {"Uses CAS sharpening when the 3D scene is enlarged (only when the 3D resolution is below 1).",
      "Utilise l'accentuation CAS quand la scène 3D est agrandie (seulement quand la résolution 3D "
      "est inférieure à 1).",
      "Verwendet CAS-Schärfung beim Vergrößern der 3D-Szene (nur bei einer 3D-Auflösung unter 1).",
      "Usa el enfoque CAS al agrandar la escena 3D (solo cuando la resolución 3D es menor que 1).",
      "Usa la nitidezza CAS quando la scena 3D viene ingrandita (solo con risoluzione 3D "
      "inferiore a 1)."}},
    {"tbrb_native_scene_cas_sharpness",
     {"Enlargement sharpness", "Netteté de l'agrandissement", "Schärfe der Vergrößerung",
      "Nitidez del escalado", "Nitidezza dell'upscaling"},
     {"How strong the sharpening of the enlarged scene is, 0 to 1 (0 = off).",
      "Force de l'accentuation de la scène agrandie, de 0 à 1 (0 = désactivée).",
      "Stärke der Schärfung der vergrößerten Szene, 0 bis 1 (0 = aus).",
      "Intensidad del enfoque de la escena agrandada, de 0 a 1 (0 = desactivado).",
      "Intensità della nitidezza della scena ingrandita, da 0 a 1 (0 = disattivata)."}},
    {"tbrb_native_skip_bloom",
     {"Skip bloom (test)", "Sans halo lumineux (test)", "Bloom auslassen (Test)",
      "Omitir resplandor (prueba)", "Salta il bagliore (test)"},
     {"Frame-rate test: the glow effect isn't redrawn and keeps the previous frame's glow.",
      "Test de fréquence : le halo lumineux n'est pas redessiné et garde celui de l'image "
      "précédente.",
      "Bildratentest: Der Leuchteffekt wird nicht neu gezeichnet und behält den des vorigen Bildes.",
      "Prueba de velocidad: el resplandor no se redibuja y conserva el del fotograma anterior.",
      "Test di frequenza: il bagliore non viene ridisegnato e resta quello del fotogramma "
      "precedente."}},
    {"tbrb_native_skip_shadows",
     {"Skip shadows (test)", "Sans ombres (test)", "Schatten auslassen (Test)",
      "Omitir sombras (prueba)", "Salta le ombre (test)"},
     {"Frame-rate test: the shadow map isn't redrawn and keeps the previous frame's shadows.",
      "Test de fréquence : la carte d'ombres n'est pas redessinée et garde les ombres de l'image "
      "précédente.",
      "Bildratentest: Die Schattenkarte wird nicht neu gezeichnet und behält die Schatten des "
      "vorigen Bildes.",
      "Prueba de velocidad: el mapa de sombras no se redibuja y conserva las sombras del fotograma "
      "anterior.",
      "Test di frequenza: la mappa delle ombre non viene ridisegnata e resta quella del fotogramma "
      "precedente."}},
    {"tbrb_native_depth24",
     {"Compact depth buffer", "Tampon de profondeur compact", "Kompakter Tiefenpuffer",
      "Búfer de profundidad compacto", "Buffer di profondità compatto"},
     {"Stores depth in 32 bits per pixel instead of 64, which saves GPU memory bandwidth.",
      "Stocke la profondeur sur 32 bits par pixel au lieu de 64, ce qui économise de la bande "
      "passante mémoire GPU.",
      "Speichert die Tiefe mit 32 statt 64 Bit pro Pixel, das spart GPU-Speicherbandbreite.",
      "Guarda la profundidad en 32 bits por píxel en lugar de 64, lo que ahorra ancho de banda de "
      "memoria de la GPU.",
      "Memorizza la profondità a 32 bit per pixel invece di 64, risparmiando banda di memoria "
      "della GPU."}},
    {"tbrb_renderer",
     {"Renderer", "Moteur de rendu", "Renderer", "Renderizador", "Renderer"},
     {"native = the port's own Vulkan renderer (the one it is tested with). xenos = the SDK's "
      "emulated Xbox 360 GPU (correct but slow on the Switch).",
      "native = le moteur Vulkan du port (celui avec lequel il est testé). xenos = le GPU "
      "Xbox 360 émulé du SDK (correct mais lent sur Switch).",
      "native = der eigene Vulkan-Renderer des Ports (mit dem er getestet wird). xenos = die "
      "emulierte Xbox-360-GPU des SDK (korrekt, aber langsam auf der Switch).",
      "native = el renderizador Vulkan propio del port (con el que se prueba). xenos = la GPU de "
      "Xbox 360 emulada del SDK (correcta pero lenta en la Switch).",
      "native = il renderer Vulkan del port (quello con cui è testato). xenos = la GPU Xbox 360 "
      "emulata dell'SDK (corretta ma lenta su Switch)."}},

    // Audio
    {"tbrb_volume",
     {"Volume", "Volume", "Lautstärke", "Volumen", "Volume"},
     {"The game's own volume, apart from the console's. 100 = the game's full level.",
      "Le volume propre au jeu, indépendant de celui de la console. 100 = le niveau maximal du "
      "jeu.",
      "Die eigene Lautstärke des Spiels, unabhängig von der Konsole. 100 = volle Lautstärke des "
      "Spiels.",
      "El volumen propio del juego, aparte del de la consola. 100 = el nivel máximo del juego.",
      "Il volume del gioco, separato da quello della console. 100 = il livello massimo del "
      "gioco."}},
    {"tbrb_mic",
     {"Microphone", "Micro", "Mikrofon", "Micrófono", "Microfono"},
     {"auto: a headset with a microphone on the 3.5 mm jack, or a USB microphone the system "
      "lists, sings the vocals. off: no microphone. Bluetooth microphones can't be used.",
      "auto : un casque avec micro sur la prise 3,5 mm, ou un micro USB reconnu par le système, "
      "sert pour le chant. off : pas de micro. Les micros Bluetooth ne sont pas utilisables.",
      "auto: Ein Headset mit Mikrofon an der 3,5-mm-Buchse oder ein vom System erkanntes "
      "USB-Mikrofon singt den Gesang. off: kein Mikrofon. Bluetooth-Mikrofone gehen nicht.",
      "auto: unos auriculares con micrófono en el conector de 3,5 mm, o un micrófono USB que el "
      "sistema reconozca, sirve para cantar. off: sin micrófono. Los micrófonos Bluetooth no se "
      "pueden usar.",
      "auto: delle cuffie con microfono sul jack da 3,5 mm, o un microfono USB riconosciuto dal "
      "sistema, serve per cantare. off: nessun microfono. I microfoni Bluetooth non si possono "
      "usare."}},
    {"tbrb_audio_poll_60hz",
     {"Audio at 60 Hz", "Audio à 60 Hz", "Audio mit 60 Hz", "Audio a 60 Hz", "Audio a 60 Hz"},
     {"Polls the game's audio 60 times a second when the game runs slower, so songs keep their "
      "speed at low frame rates.",
      "Interroge l'audio du jeu 60 fois par seconde quand le jeu ralentit, pour que les chansons "
      "gardent leur vitesse à basse fréquence.",
      "Fragt das Audio des Spiels 60-mal pro Sekunde ab, wenn das Spiel langsamer läuft, damit "
      "Songs bei niedriger Bildrate ihr Tempo halten.",
      "Consulta el audio del juego 60 veces por segundo cuando el juego va más lento, para que las "
      "canciones mantengan su velocidad con pocos fotogramas.",
      "Interroga l'audio del gioco 60 volte al secondo quando il gioco rallenta, così i brani "
      "mantengono la velocità a bassa frequenza."}},
    {"tbrb_audio_thread_priority",
     {"Audio thread priority", "Priorité des threads audio", "Priorität der Audio-Threads",
      "Prioridad de los hilos de audio", "Priorità dei thread audio"},
     {"System priority of the game's music and mixer threads (0x2D = above the game's other "
      "threads; 0 = unchanged).",
      "Priorité système des threads de musique et de mixage du jeu (0x2D = au-dessus des autres "
      "threads du jeu ; 0 = inchangée).",
      "Systempriorität der Musik- und Mixer-Threads des Spiels (0x2D = über den anderen Threads "
      "des Spiels; 0 = unverändert).",
      "Prioridad del sistema para los hilos de música y mezcla del juego (0x2D = por encima de los "
      "demás hilos del juego; 0 = sin cambios).",
      "Priorità di sistema dei thread di musica e mixer del gioco (0x2D = sopra gli altri thread "
      "del gioco; 0 = invariata)."}},
    {"tbrb_music_refill_after_mix",
     {"Refill music after mixing", "Remplir la musique après le mixage",
      "Musik nach dem Mischen nachfüllen", "Rellenar la música tras mezclar",
      "Riempire la musica dopo il mixaggio"},
     {"Refills the music buffer right after each mix so no part is skipped (songs keep their real "
      "speed).",
      "Remplit le tampon de musique juste après chaque mixage pour ne rien sauter (les chansons "
      "gardent leur vraie vitesse).",
      "Füllt den Musikpuffer direkt nach jedem Mischen nach, damit nichts übersprungen wird "
      "(Songs behalten ihr echtes Tempo).",
      "Rellena el búfer de música justo después de cada mezcla para que no se salte nada (las "
      "canciones mantienen su velocidad real).",
      "Riempie il buffer della musica subito dopo ogni mixaggio così non si salta niente (i brani "
      "mantengono la velocità reale)."}},
    {"tbrb_song_stream_catchup",
     {"Song stream catch-up", "Rattrapage du flux des chansons", "Song-Stream aufholen",
      "Recuperación del flujo de canciones", "Recupero del flusso dei brani"},
     {"Every track of a song refills the mixer as soon as it can (songs keep their real speed). "
      "Off: the game's own rule.",
      "Chaque piste d'une chanson remplit le mixeur dès qu'elle peut (les chansons gardent leur "
      "vraie vitesse). Désactivé : la règle du jeu.",
      "Jede Spur eines Songs füllt den Mixer, sobald sie kann (Songs behalten ihr echtes Tempo). "
      "Aus: die Regel des Spiels.",
      "Cada pista de una canción rellena el mezclador en cuanto puede (las canciones mantienen su "
      "velocidad real). Desactivado: la regla del juego.",
      "Ogni traccia di un brano riempie il mixer appena può (i brani mantengono la velocità "
      "reale). Disattivato: la regola del gioco."}},

    // Controls
    {"tbrb_instruments",
     {"Instrument", "Instrument", "Instrument", "Instrumento", "Strumento"},
     {"Instrument of each controller, comma-separated per player, typed in English: guitar, bass, "
      "drums or gamepad (vocals, needs a microphone). Missing entries repeat the last one.",
      "Instrument de chaque manette, séparé par des virgules par joueur, écrit en anglais : "
      "guitar, bass, drums ou gamepad (chant, micro nécessaire). Les entrées manquantes répètent "
      "la dernière.",
      "Instrument jedes Controllers, pro Spieler durch Kommas getrennt, auf Englisch: guitar, "
      "bass, drums oder gamepad (Gesang, braucht ein Mikrofon). Fehlende Einträge wiederholen den "
      "letzten.",
      "Instrumento de cada mando, separado por comas por jugador, escrito en inglés: guitar, bass, "
      "drums o gamepad (voz, necesita micrófono). Las entradas que faltan repiten la última.",
      "Strumento di ogni controller, separato da virgole per giocatore, scritto in inglese: "
      "guitar, bass, drums o gamepad (voce, serve un microfono). Le voci mancanti ripetono "
      "l'ultima."}},
    {"tbrb_controls",
     {"Layout", "Disposition", "Belegung", "Esquema", "Schema"},
     {"Triggers: ZL green, L red, R yellow, ZR blue, B orange. Xbox: the Switch buttons in the "
      "Xbox positions. Custom: the buttons chosen below.",
      "Gâchettes : ZL vert, L rouge, R jaune, ZR bleu, B orange. Xbox : les boutons Switch aux "
      "places Xbox. Personnalisées : les boutons choisis ci-dessous.",
      "Schultertasten: ZL Grün, L Rot, R Gelb, ZR Blau, B Orange. Xbox: die Switch-Tasten an den "
      "Xbox-Positionen. Eigene: die unten gewählten Tasten.",
      "Gatillos: ZL verde, L rojo, R amarillo, ZR azul, B naranja. Xbox: los botones de Switch en "
      "las posiciones de Xbox. Personalizados: los botones elegidos abajo.",
      "Grilletti: ZL verde, L rosso, R giallo, ZR blu, B arancione. Xbox: i tasti Switch nelle "
      "posizioni Xbox. Personalizzati: i tasti scelti sotto."}},
    {"tbrb_auto_strum",
     {"Fret buttons strum", "Les boutons grattent", "Bundtasten schlagen an",
      "Los botones rasguean", "I tasti pennano"},
     {"Pressing a fret button also strums, so a note counts without the D-pad. Off: hold the "
      "frets and strum with D-pad up/down.",
      "Appuyer sur un bouton de frette gratte aussi, la note compte sans la croix. Désactivé : "
      "maintenez les frettes et grattez avec la croix haut/bas.",
      "Ein Druck auf eine Bundtaste schlägt auch an, die Note zählt ohne Steuerkreuz. Aus: Bünde "
      "halten und mit Steuerkreuz hoch/runter anschlagen.",
      "Pulsar un botón de traste también rasguea, la nota cuenta sin la cruceta. Desactivado: "
      "mantén los trastes y rasguea con la cruceta arriba/abajo.",
      "Premere un tasto colorato penna anche, la nota conta senza la croce. Disattivato: tieni "
      "i tasti colorati e penna con la croce su/giù."}},
    {"tbrb_chord_window_ms",
     {"Chord window (ms)", "Fenêtre d'accord (ms)", "Akkordfenster (ms)", "Ventana de acorde (ms)",
      "Finestra accordo (ms)"},
     {"With fret buttons strum: how long the strum waits for the other frets of a chord after the "
      "first press. 0 = at once.",
      "Avec les boutons qui grattent : combien de temps le grattage attend les autres frettes d'un "
      "accord après la première. 0 = immédiat.",
      "Wenn Bundtasten anschlagen: wie lange der Anschlag nach dem ersten Druck auf die anderen "
      "Bünde eines Akkords wartet. 0 = sofort.",
      "Con los botones que rasguean: cuánto espera el rasgueo a los demás trastes de un acorde "
      "tras la primera pulsación. 0 = al instante.",
      "Con i tasti che pennano: quanto la pennata aspetta gli altri tasti di un accordo dopo la "
      "prima pressione. 0 = subito."}},
    {"tbrb_whammy",
     {"Whammy", "Vibrato", "Whammy", "Palanca de trémolo", "Leva del vibrato"},
     {"Which stick bends sustained notes.", "Le stick qui fait vibrer les notes tenues.",
      "Welcher Stick gehaltene Noten verbiegt.", "Qué stick dobla las notas sostenidas.",
      "Quale levetta piega le note tenute."}},
    {"tbrb_menu_back_b",
     {"B goes back in menus", "B pour revenir dans les menus", "B geht in Menüs zurück",
      "B vuelve atrás en los menús", "B torna indietro nei menu"},
     {"In menus and the pause menu, B is Back. During a song it is the orange fret. Y also goes "
      "back.",
      "Dans les menus et le menu pause, B sert à revenir. Pendant une chanson, c'est la frette "
      "orange. Y revient aussi.",
      "In Menüs und im Pausenmenü ist B Zurück. Während eines Songs ist es der orange Bund. Y geht "
      "auch zurück.",
      "En los menús y en el menú de pausa, B es Atrás. Durante una canción es el traste naranja. Y "
      "también vuelve atrás.",
      "Nei menu e nel menu di pausa, B è Indietro. Durante un brano è il tasto arancione. Anche Y "
      "torna indietro."}},
    {"tbrb_drum_controls",
     {"Drums layout", "Disposition batterie", "Schlagzeug-Belegung", "Esquema de batería",
      "Schema batteria"},
     {"Triggers: ZL red, L yellow, R blue, ZR green, B or D-pad down the kick pedal. Letters: "
      "A green, B red, Y yellow, X blue, any shoulder button the kick pedal.",
      "Gâchettes : ZL rouge, L jaune, R bleu, ZR vert, B ou croix bas la pédale. Lettres : A vert, "
      "B rouge, Y jaune, X bleu, n'importe quelle gâchette la pédale.",
      "Schultertasten: ZL Rot, L Gelb, R Blau, ZR Grün, B oder Steuerkreuz runter das Fußpedal. "
      "Buchstaben: A Grün, B Rot, Y Gelb, X Blau, jede Schultertaste das Fußpedal.",
      "Gatillos: ZL rojo, L amarillo, R azul, ZR verde, B o cruceta abajo el pedal. Letras: A "
      "verde, B rojo, Y amarillo, X azul, cualquier botón superior el pedal.",
      "Grilletti: ZL rosso, L giallo, R blu, ZR verde, B o croce giù il pedale. Lettere: A verde, "
      "B rosso, Y giallo, X blu, qualsiasi tasto dorsale il pedale."}},
    {"tbrb_switch_prompts",
     {"Switch button prompts", "Icônes des boutons Switch", "Switch-Tastensymbole",
      "Indicaciones de botones de Switch", "Icone dei tasti Switch"},
     {"The game's button prompts show the Switch buttons of your controls instead of the Xbox 360 "
      "buttons and the coloured frets.",
      "Les indications de boutons du jeu montrent les boutons Switch de vos commandes au lieu des "
      "boutons Xbox 360 et des frettes colorées.",
      "Die Tastenhinweise des Spiels zeigen die Switch-Tasten deiner Steuerung statt der "
      "Xbox-360-Tasten und der farbigen Bünde.",
      "Las indicaciones de botones del juego muestran los botones de Switch de tus controles en "
      "lugar de los de Xbox 360 y los trastes de colores.",
      "Le indicazioni dei tasti del gioco mostrano i tasti Switch dei tuoi comandi invece dei "
      "tasti Xbox 360 e dei tasti colorati."}},
    {"tbrb_rumble",
     {"Vibration", "Vibration", "Vibration", "Vibración", "Vibrazione"},
     {"HD Rumble when you play: a light tick for a hit, a double buzz for a wrong press. Joy-Con "
      "and Pro Controller only.",
      "HD Rumble quand vous jouez : un petit tic pour une note réussie, un double bourdonnement "
      "pour une erreur. Joy-Con et manette Pro uniquement.",
      "HD Rumble beim Spielen: ein leichtes Ticken für einen Treffer, ein doppeltes Brummen für "
      "einen Fehlgriff. Nur Joy-Con und Pro Controller.",
      "HD Rumble al tocar: un toque suave por acierto, un doble zumbido por fallo. Solo Joy-Con y "
      "mando Pro.",
      "HD Rumble mentre suoni: un leggero tic per una nota presa, un doppio ronzio per un errore. "
      "Solo Joy-Con e controller Pro."}},
    {"tbrb_rumble_strength",
     {"Vibration strength (%)", "Force de la vibration (%)", "Vibrationsstärke (%)",
      "Intensidad de la vibración (%)", "Intensità della vibrazione (%)"},
     {"20 to 100. 40 is light.", "De 20 à 100. 40 est léger.", "20 bis 100. 40 ist leicht.",
      "De 20 a 100. 40 es suave.", "Da 20 a 100. 40 è leggera."}},
    {"tbrb_map_green",
     {"Custom: green", "Personnalisée : vert", "Eigene: Grün", "Personalizado: verde",
      "Personalizzato: verde"},
     {"Green fret with the custom layout.", "Frette verte avec la disposition personnalisée.",
      "Grüner Bund mit der eigenen Belegung.", "Traste verde con el esquema personalizado.",
      "Tasto verde con lo schema personalizzato."}},
    {"tbrb_map_red",
     {"Custom: red", "Personnalisée : rouge", "Eigene: Rot", "Personalizado: rojo",
      "Personalizzato: rosso"},
     {"Red fret with the custom layout.", "Frette rouge avec la disposition personnalisée.",
      "Roter Bund mit der eigenen Belegung.", "Traste rojo con el esquema personalizado.",
      "Tasto rosso con lo schema personalizzato."}},
    {"tbrb_map_yellow",
     {"Custom: yellow", "Personnalisée : jaune", "Eigene: Gelb", "Personalizado: amarillo",
      "Personalizzato: giallo"},
     {"Yellow fret with the custom layout.", "Frette jaune avec la disposition personnalisée.",
      "Gelber Bund mit der eigenen Belegung.", "Traste amarillo con el esquema personalizado.",
      "Tasto giallo con lo schema personalizzato."}},
    {"tbrb_map_blue",
     {"Custom: blue", "Personnalisée : bleu", "Eigene: Blau", "Personalizado: azul",
      "Personalizzato: blu"},
     {"Blue fret with the custom layout.", "Frette bleue avec la disposition personnalisée.",
      "Blauer Bund mit der eigenen Belegung.", "Traste azul con el esquema personalizado.",
      "Tasto blu con lo schema personalizzato."}},
    {"tbrb_map_orange",
     {"Custom: orange", "Personnalisée : orange", "Eigene: Orange", "Personalizado: naranja",
      "Personalizzato: arancione"},
     {"Orange fret with the custom layout.", "Frette orange avec la disposition personnalisée.",
      "Oranger Bund mit der eigenen Belegung.", "Traste naranja con el esquema personalizado.",
      "Tasto arancione con lo schema personalizzato."}},
    {"tbrb_map_overdrive",
     {"Custom: overdrive", "Personnalisée : overdrive", "Eigene: Overdrive",
      "Personalizado: overdrive", "Personalizzato: overdrive"},
     {"Overdrive with the custom layout (Minus always works too).",
      "Overdrive avec la disposition personnalisée (Moins marche toujours aussi).",
      "Overdrive mit der eigenen Belegung (Minus geht immer auch).",
      "Overdrive con el esquema personalizado (Menos siempre funciona también).",
      "Overdrive con lo schema personalizzato (anche Meno funziona sempre)."}},
    {"tbrb_map_strum_up",
     {"Custom: strum up", "Personnalisée : gratter haut", "Eigene: Anschlag hoch",
      "Personalizado: rasgueo arriba", "Personalizzato: pennata su"},
     {"Strum up (and menu up) with the custom layout.",
      "Gratter vers le haut (et menu haut) avec la disposition personnalisée.",
      "Anschlag nach oben (und Menü hoch) mit der eigenen Belegung.",
      "Rasgueo hacia arriba (y menú arriba) con el esquema personalizado.",
      "Pennata verso l'alto (e menu su) con lo schema personalizzato."}},
    {"tbrb_map_strum_down",
     {"Custom: strum down", "Personnalisée : gratter bas", "Eigene: Anschlag runter",
      "Personalizado: rasgueo abajo", "Personalizzato: pennata giù"},
     {"Strum down (and menu down) with the custom layout.",
      "Gratter vers le bas (et menu bas) avec la disposition personnalisée.",
      "Anschlag nach unten (und Menü runter) mit der eigenen Belegung.",
      "Rasgueo hacia abajo (y menú abajo) con el esquema personalizado.",
      "Pennata verso il basso (e menu giù) con lo schema personalizzato."}},
    {"input_xbox_layout",
     {"Xbox layout", "Disposition Xbox", "Xbox-Belegung", "Esquema Xbox", "Schema Xbox"},
     {"PC test build only: the test pad's buttons by position.",
      "Version de test PC uniquement : les boutons de la manette de test par position.",
      "Nur PC-Testversion: die Tasten des Test-Pads nach Position.",
      "Solo versión de prueba de PC: los botones del mando de prueba por posición.",
      "Solo versione di test PC: i tasti del controller di test per posizione."}},

    // Game
    {"tbrb_language",
     {"Language", "Langue", "Sprache", "Idioma", "Lingua"},
     {"Language of the game's text and menus. Auto: the Switch's system language if the game has "
      "it, otherwise English.",
      "Langue des textes et des menus du jeu. Auto : la langue de la Switch si le jeu l'a, sinon "
      "l'anglais.",
      "Sprache der Texte und Menüs des Spiels. Auto: die Systemsprache der Switch, wenn das Spiel "
      "sie hat, sonst Englisch.",
      "Idioma de los textos y menús del juego. Automático: el idioma de la Switch si el juego lo "
      "tiene; si no, inglés.",
      "Lingua dei testi e dei menu del gioco. Automatico: la lingua della Switch se il gioco ce "
      "l'ha, altrimenti l'inglese."}},
    {"tbrb_player_name",
     {"Player name", "Nom du joueur", "Spielername", "Nombre del jugador", "Nome del giocatore"},
     {"Name the game shows for the player. Empty: the name of the Switch user.",
      "Nom que le jeu affiche pour le joueur. Vide : le nom de l'utilisateur Switch.",
      "Name, den das Spiel für den Spieler zeigt. Leer: der Name des Switch-Nutzers.",
      "Nombre que muestra el juego para el jugador. Vacío: el nombre del usuario de la Switch.",
      "Nome che il gioco mostra per il giocatore. Vuoto: il nome dell'utente della Switch."}},
    {"tbrb_dlc",
     {"Downloadable content", "Contenu téléchargeable", "Zusatzinhalte", "Contenido descargable",
      "Contenuti scaricabili"},
     {"Loads the Xbox 360 DLC packages copied to the dlc folder (switch/tbrb-nx/dlc/), so their "
      "songs are in the song list.",
      "Charge les packs DLC Xbox 360 copiés dans le dossier dlc (switch/tbrb-nx/dlc/), pour que "
      "leurs chansons soient dans la liste.",
      "Lädt die in den Ordner dlc (switch/tbrb-nx/dlc/) kopierten Xbox-360-DLC-Pakete, damit ihre "
      "Songs in der Songliste sind.",
      "Carga los paquetes DLC de Xbox 360 copiados en la carpeta dlc (switch/tbrb-nx/dlc/), para "
      "que sus canciones estén en la lista.",
      "Carica i pacchetti DLC Xbox 360 copiati nella cartella dlc (switch/tbrb-nx/dlc/), così i "
      "loro brani sono nell'elenco."}},
    {"tbrb_dlc_folder",
     {"DLC folder", "Dossier DLC", "DLC-Ordner", "Carpeta de DLC", "Cartella DLC"},
     {"Where the DLC packages are. Empty: the dlc folder next to tbrb.nro.",
      "Emplacement des packs DLC. Vide : le dossier dlc à côté de tbrb.nro.",
      "Wo die DLC-Pakete liegen. Leer: der Ordner dlc neben tbrb.nro.",
      "Dónde están los paquetes DLC. Vacío: la carpeta dlc junto a tbrb.nro.",
      "Dove sono i pacchetti DLC. Vuoto: la cartella dlc accanto a tbrb.nro."}},
    {"tbrb_discord",
     {"Discord status", "Statut Discord", "Discord-Status", "Estado de Discord",
      "Stato di Discord"},
     {"With Switch Discord Activity installed, Discord shows The Beatles: Rock Band and what you "
      "are doing instead of \"Homebrew\".",
      "Avec Switch Discord Activity installé, Discord affiche The Beatles: Rock Band et ce que "
      "vous faites au lieu de « Homebrew ».",
      "Mit installiertem Switch Discord Activity zeigt Discord The Beatles: Rock Band und was du "
      "gerade tust statt „Homebrew“.",
      "Con Switch Discord Activity instalado, Discord muestra The Beatles: Rock Band y lo que "
      "estás haciendo en lugar de «Homebrew».",
      "Con Switch Discord Activity installato, Discord mostra The Beatles: Rock Band e cosa stai "
      "facendo invece di «Homebrew»."}},
    {"tbrb_discord_icon",
     {"Discord picture", "Image Discord", "Discord-Bild", "Imagen de Discord",
      "Immagine di Discord"},
     {"The picture next to the game on Discord: one of the port's two icons, or none.",
      "L'image à côté du jeu sur Discord : une des deux icônes du port, ou aucune.",
      "Das Bild neben dem Spiel auf Discord: eines der zwei Symbole des Ports oder keines.",
      "La imagen junto al juego en Discord: uno de los dos iconos del port, o ninguna.",
      "L'immagine accanto al gioco su Discord: una delle due icone del port, o nessuna."}},
    {"tbrb_update_check",
     {"Automatic updates", "Mises à jour automatiques", "Automatische Updates",
      "Actualizaciones automáticas", "Aggiornamenti automatici"},
     {"Looks for a newer version on GitHub when the game starts. Nothing is downloaded without "
      "asking.",
      "Cherche une version plus récente sur GitHub au démarrage du jeu. Rien n'est téléchargé "
      "sans demander.",
      "Sucht beim Spielstart auf GitHub nach einer neueren Version. Nichts wird ohne Nachfrage "
      "heruntergeladen.",
      "Busca una versión más reciente en GitHub al iniciar el juego. No se descarga nada sin "
      "preguntar.",
      "Cerca una versione più recente su GitHub all'avvio del gioco. Non viene scaricato nulla "
      "senza chiedere."}},
    {"tbrb_settings_menu",
     {"Settings in the main menu", "Réglages dans le menu principal", "Einstellungen im Hauptmenü",
      "Ajustes en el menú principal", "Impostazioni nel menu principale"},
     {"Adds the SETTINGS menu to the game's main menu.",
      "Ajoute le menu RÉGLAGES au menu principal du jeu.",
      "Fügt das Menü EINSTELLUNGEN zum Hauptmenü des Spiels hinzu.",
      "Añade el menú AJUSTES al menú principal del juego.",
      "Aggiunge il menu IMPOSTAZIONI al menu principale del gioco."}},
    {"tbrb_offline_menus",
     {"Menus without online features", "Menus sans fonctions en ligne", "Menüs ohne Online-Teile",
      "Menús sin funciones en línea", "Menu senza funzioni online"},
     {"Hides the game's Xbox LIVE parts (online modes, leaderboards, Music Store...). Off: the "
      "menus as on the disc.",
      "Masque les parties Xbox LIVE du jeu (modes en ligne, classements, Music Store...). "
      "Désactivé : les menus comme sur le disque.",
      "Blendet die Xbox-LIVE-Teile des Spiels aus (Online-Modi, Bestenlisten, Music Store...). "
      "Aus: die Menüs wie auf der Disc.",
      "Oculta las partes de Xbox LIVE del juego (modos en línea, clasificaciones, Music "
      "Store...). Desactivado: los menús como en el disco.",
      "Nasconde le parti Xbox LIVE del gioco (modalità online, classifiche, Music Store...). "
      "Disattivato: i menu come sul disco."}},

    // Diagnostics
    {"tbrb_diagnostics",
     {"Diagnostic log", "Journal de diagnostic", "Diagnoseprotokoll", "Registro de diagnóstico",
      "Log di diagnostica"},
     {"Logs the files the game opens and a progress line every five seconds.",
      "Note les fichiers ouverts par le jeu et une ligne de progression toutes les cinq secondes.",
      "Protokolliert die vom Spiel geöffneten Dateien und alle fünf Sekunden eine "
      "Fortschrittszeile.",
      "Registra los archivos que abre el juego y una línea de progreso cada cinco segundos.",
      "Registra i file aperti dal gioco e una riga di avanzamento ogni cinque secondi."}},
    {"tbrb_slow_frame_log_ms",
     {"Slow frame log (ms)", "Journal des images lentes (ms)", "Protokoll langsamer Bilder (ms)",
      "Registro de fotogramas lentos (ms)", "Log dei fotogrammi lenti (ms)"},
     {"Logs a frame that took longer than this (at most 6 every 10 seconds).",
      "Note une image qui a pris plus que cela (6 au plus toutes les 10 secondes).",
      "Protokolliert ein Bild, das länger dauerte (höchstens 6 alle 10 Sekunden).",
      "Registra un fotograma que tardó más que esto (como mucho 6 cada 10 segundos).",
      "Registra un fotogramma che ha impiegato più di questo (al massimo 6 ogni 10 secondi)."}},
    {"tbrb_stack_sampling",
     {"Stack sampling", "Échantillonnage des piles", "Stack-Sampling", "Muestreo de pilas",
      "Campionamento degli stack"},
     {"Makes the profiler sample every thread once per millisecond. Only for diagnosis: it slows "
      "the game.",
      "Fait échantillonner chaque thread par le profileur une fois par milliseconde. Pour le "
      "diagnostic uniquement : cela ralentit le jeu.",
      "Lässt den Profiler jeden Thread einmal pro Millisekunde abtasten. Nur zur Diagnose: Es "
      "bremst das Spiel.",
      "Hace que el perfilador muestree cada hilo una vez por milisegundo. Solo para diagnóstico: "
      "ralentiza el juego.",
      "Fa campionare ogni thread al profiler una volta al millisecondo. Solo per diagnostica: "
      "rallenta il gioco."}},
    {"tbrb_native_format_log",
     {"Render target log", "Journal des cibles de rendu", "Protokoll der Render-Ziele",
      "Registro de destinos de render", "Log dei target di rendering"},
     {"Logs one line per render target created (format, size, scale).",
      "Note une ligne par cible de rendu créée (format, taille, échelle).",
      "Protokolliert eine Zeile pro erstelltem Render-Ziel (Format, Größe, Skalierung).",
      "Registra una línea por destino de render creado (formato, tamaño, escala).",
      "Registra una riga per ogni target di rendering creato (formato, dimensione, scala)."}},
    {"tbrb_native_swap_log",
     {"Frame swap log", "Journal des échanges d'images", "Protokoll der Bildwechsel",
      "Registro de cambios de fotograma", "Log degli scambi di fotogramma"},
     {"Logs one line per frame shown (format, resolve, wait time).",
      "Note une ligne par image affichée (format, résolution, temps d'attente).",
      "Protokolliert eine Zeile pro gezeigtem Bild (Format, Resolve, Wartezeit).",
      "Registra una línea por fotograma mostrado (formato, resolve, tiempo de espera).",
      "Registra una riga per ogni fotogramma mostrato (formato, resolve, tempo di attesa)."}},
    {"tbrb_native_rt_trace",
     {"Render pass trace", "Trace des passes de rendu", "Trace der Render-Durchgänge",
      "Traza de pasadas de render", "Traccia delle passate di rendering"},
     {"Logs the passes, resolves and copies of frames N and N+1 (0 = off).",
      "Note les passes, résolutions et copies des images N et N+1 (0 = désactivé).",
      "Protokolliert Durchgänge, Resolves und Kopien der Bilder N und N+1 (0 = aus).",
      "Registra las pasadas, resolves y copias de los fotogramas N y N+1 (0 = desactivado).",
      "Registra passate, resolve e copie dei fotogrammi N e N+1 (0 = disattivato)."}},
    {"tbrb_native_texture_trace",
     {"Texture trace", "Trace des textures", "Textur-Trace", "Traza de texturas",
      "Traccia delle texture"},
     {"Logs the textures each draw uses in frames N and N+1 (0 = off).",
      "Note les textures utilisées par chaque dessin dans les images N et N+1 (0 = désactivé).",
      "Protokolliert die Texturen jedes Zeichenaufrufs in den Bildern N und N+1 (0 = aus).",
      "Registra las texturas de cada dibujo en los fotogramas N y N+1 (0 = desactivado).",
      "Registra le texture di ogni disegno nei fotogrammi N e N+1 (0 = disattivato)."}},
    {"tbrb_native_texture_trace_addr",
     {"Texture trace address", "Adresse de la trace des textures", "Adresse des Textur-Trace",
      "Dirección de la traza de texturas", "Indirizzo della traccia delle texture"},
     {"With the texture trace on, only logs the texture at this address (0 = all).",
      "Avec la trace des textures, ne note que la texture à cette adresse (0 = toutes).",
      "Bei aktivem Textur-Trace nur die Textur an dieser Adresse protokollieren (0 = alle).",
      "Con la traza de texturas activa, solo registra la textura de esta dirección (0 = todas).",
      "Con la traccia delle texture attiva, registra solo la texture a questo indirizzo "
      "(0 = tutte)."}},
    {"tbrb_native_texture_trace_every",
     {"Texture trace interval", "Intervalle de la trace des textures", "Intervall des Textur-Trace",
      "Intervalo de la traza de texturas", "Intervallo della traccia delle texture"},
     {"With the texture trace on, logs 2 frames every N frames (0 = off).",
      "Avec la trace des textures, note 2 images toutes les N images (0 = désactivé).",
      "Bei aktivem Textur-Trace 2 Bilder alle N Bilder protokollieren (0 = aus).",
      "Con la traza de texturas activa, registra 2 fotogramas cada N (0 = desactivado).",
      "Con la traccia delle texture attiva, registra 2 fotogrammi ogni N (0 = disattivato)."}},
    {"tbrb_native_gpu_profile_every",
     {"GPU profile interval", "Intervalle du profil GPU", "Intervall des GPU-Profils",
      "Intervalo del perfil de GPU", "Intervallo del profilo GPU"},
     {"Profiles one frame in N (1 = every frame).", "Profile une image sur N (1 = toutes).",
      "Profiliert eines von N Bildern (1 = jedes).", "Perfila uno de cada N fotogramas (1 = todos).",
      "Profila un fotogramma ogni N (1 = tutti)."}},
    {"tbrb_native_gpu_profile_slow_ms",
     {"GPU profile slow limit (ms)", "Seuil lent du profil GPU (ms)",
      "Langsam-Grenze des GPU-Profils (ms)", "Límite lento del perfil de GPU (ms)",
      "Soglia lenta del profilo GPU (ms)"},
     {"With the GPU timing log on, logs the breakdown of every submission slower than this "
      "(0 = off).",
      "Avec le journal des temps GPU, note le détail de chaque envoi plus lent que cela "
      "(0 = désactivé).",
      "Bei aktivem GPU-Zeitprotokoll die Aufschlüsselung jeder langsameren Übermittlung "
      "protokollieren (0 = aus).",
      "Con el registro de tiempos de GPU activo, registra el desglose de cada envío más lento que "
      "esto (0 = desactivado).",
      "Con il log dei tempi GPU attivo, registra il dettaglio di ogni invio più lento di questo "
      "(0 = disattivato)."}},
};

inline const TbrbSettingText* TbrbFindSettingText(const std::string& name) {
  for (const TbrbSettingText& t : kTbrbSettingTexts) {
    if (name == t.name) return &t;
  }
  return nullptr;
}

// A choice's word in the game's language (the value saved stays the English one); nullptr for a
// value shown as it is (button names, technical values).
inline const char* TbrbChoiceText(const std::string& value) {
  struct Choice {
    const char* value;
    TbrbText text;
  };
  static const Choice kChoices[] = {
      {"auto", {"Auto", "Auto", "Auto", "Automático", "Automatico"}},
      {"off", {"Off", "Désactivé", "Aus", "Desactivado", "Disattivato"}},
      // As the game's SETTINGS menu names them (tbrb_ctl_*, tbrb_drum_face).
      {"triggers", {"Triggers", "Gâchettes", "Schultertasten", "Gatillos", "Grilletti"}},
      {"original", {"Xbox", "Xbox", "Xbox", "Xbox", "Xbox"}},
      {"custom", {"Custom", "Personnalisées", "Eigene", "Personalizados", "Personalizzati"}},
      {"face", {"Letters", "Lettres", "Buchstaben", "Letras", "Lettere"}},
      {"right stick", {"Right stick", "Stick droit", "Rechter Stick", "Stick derecho",
                       "Levetta destra"}},
      {"left stick", {"Left stick", "Stick gauche", "Linker Stick", "Stick izquierdo",
                      "Levetta sinistra"}},
      {"sunburst", {"Sunburst", "Soleil", "Sonne", "Sol", "Sole"}},
      {"flower", {"Flower", "Fleur", "Blume", "Flor", "Fiore"}},
      {"none", {"None", "Aucune", "Keine", "Ninguna", "Nessuna"}},
      // tbrb_cpu_layout
      {"main_first", {"Main first", "Principal d'abord", "Hauptthread zuerst", "Principal primero",
                      "Principale prima"}},
      {"main_core", {"Main on core 0", "Principal sur le cœur 0", "Hauptthread auf Kern 0",
                     "Principal en el núcleo 0", "Principale sul core 0"}},
      {"game", {"Game", "Jeu", "Spiel", "Juego", "Gioco"}},
      // tbrb_menu_color
      {"orange", {"Orange", "Orange", "Orange", "Naranja", "Arancione"}},
      {"yellow", {"Yellow", "Jaune", "Gelb", "Amarillo", "Giallo"}},
      {"red", {"Red", "Rouge", "Rot", "Rojo", "Rosso"}},
      {"blue", {"Blue", "Bleu", "Blau", "Azul", "Blu"}},
      {"green", {"Green", "Vert", "Grün", "Verde", "Verde"}},
      {"pink", {"Pink", "Rose", "Rosa", "Rosa", "Rosa"}},
      {"white", {"White", "Blanc", "Weiß", "Blanco", "Bianco"}},
      {"rainbow", {"Rainbow", "Arc-en-ciel", "Regenbogen", "Arcoíris", "Arcobaleno"}},
      // Languages by their own names, as language lists usually are.
      {"english", {"English", "English", "English", "English", "English"}},
      {"french", {"Français", "Français", "Français", "Français", "Français"}},
      {"german", {"Deutsch", "Deutsch", "Deutsch", "Deutsch", "Deutsch"}},
      {"spanish", {"Español", "Español", "Español", "Español", "Español"}},
      {"italian", {"Italiano", "Italiano", "Italiano", "Italiano", "Italiano"}},
  };
  for (const Choice& c : kChoices) {
    if (value == c.value) return TbrbTr(c.text);
  }
  return nullptr;
}
