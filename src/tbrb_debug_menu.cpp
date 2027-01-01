// The debug menu: every setting of the port in clear groups, with what the console is doing, live.
//
// Opened as the SDK's settings list was: hold L + R (or Minus + Plus) and press D-pad right (F4 on a
// PC). Up to 1.0.0 that opened the SDK's list of every setting by its folder. 1.1.0 opens this menu.
//
// Its look and handling come from the game menus of two ports on the same SDK, both GPL-3.0 like
// this one: the GTA IV port (TheGabr0-AI/BigTheftNX-4, ultimate/app/src/game_menu.cpp) and the
// Prototype port (lemasterxar5/blacklight_reswitch, app/src/game_menu.cpp). As there, it is drawn
// row by row rather than with ImGui's widgets, in the console's own font: L and R go through the
// tabs, the D-pad through the rows, left and right change a value between its arrows, the chosen
// row's explanation stays at the bottom, and while the menu is open the controllers belong to it
// and not to the game. Adapted to this game: its colours, tabs and groups for this port's settings,
// the live numbers this port measures (frame times and their graph, GPU time, the venue's full
// rate, the song's speed, the clocks, each thread's CPU) and its own sections (microphone, DLC,
// Discord, the counters). Nothing of the 1.1.0 menu before it was taken away: a setting no tab
// names is under Advanced, and the last tab opens the SDK's own list of every setting.
//
// The player's options are in the game's own SETTINGS menu (tbrb_settings_menu.cpp); this menu is
// for testing and tuning. A change applies at once (or at the next start, as its row says); Y, or
// "Save to tbrb.toml" in the last tab, keeps the changes for the next time.
//
// An open ImGui window makes the presenter paint from the UI thread, which costs frames (see
// tbrb_shader_dialog.cpp): the menu exists only while it is open.
#include <algorithm>
#include <array>
#include <cfloat>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/string.h>
#include <rex/ui/imgui_dialog.h>
#include <rex/ui/imgui_drawer.h>
#include <rex/ui/keybinds.h>
#include <rex/ui/overlay/settings_overlay.h>

#include "tbrb_cores.h"
#include "tbrb_debug_texts.h"
#include "tbrb_perf.h"
#include "tbrb_usb_instruments.h"
#include "tbrb_ui_text.h"

#ifdef __SWITCH__
#include <switch.h>
#endif

REXCVAR_DEFINE_STRING(tbrb_menu_color, "orange", "TBRB/Game",
                      "Debug menu colour|The colour of the debug menu's highlights")
    .allowed({"orange", "yellow", "red", "blue", "green", "pink", "white", "rainbow"});
REXCVAR_DEFINE_INT32(tbrb_menu_opacity, 92, "TBRB/Game",
                     "Debug menu background (%)|How opaque the debug menu's background is, 40 to 100")
    .range(40, 100);

void TbrbWorldRateCounts(uint64_t* full, uint64_t* engine);
void TbrbInputCounts(uint64_t* polls, uint64_t* strums);
void TbrbBackCounts(uint64_t* menus, uint64_t* pause);
uint64_t TbrbDrumHits();
uint64_t TbrbGameFrames();
bool TbrbInSong();
std::vector<std::string> TbrbDlcLines(std::vector<std::string>* skipped, std::string* folder);
std::vector<std::string> TbrbMicLines();
std::string TbrbDiscordState();
#ifdef __SWITCH__
extern "C" size_t RexGmCommittedBytes(void);
#endif

REXCVAR_DECLARE(std::string, tbrb_cpu_layout);  // tbrb_perf.cpp

// TbrbApp::OnConfigureFonts: the menu's fonts, in the drawer's atlas (made once at the start).
void TbrbDebugMenuFonts(ImFontAtlas* atlas);

namespace {

// PC test build, $TBRB_TEST_SHOT: pictures of the menu for the release notes leave out the PC test
// build's frame rate (the header's FPS and the Live card), which says nothing about the console.
bool ShotMode() {
#if defined(TBRB_PC_TEST)
  static const bool on = std::getenv("TBRB_TEST_SHOT") != nullptr;
  return on;
#else
  return false;
#endif
}

// ---- Texts ------------------------------------------------------------------------------------

const TbrbText kTitle = {"debug menu", "menu de débogage", "Debug-Menü", "menú de depuración",
                         "menu di debug"};
const TbrbText kOn = {"On", "Oui", "An", "Sí", "Sì"};
const TbrbText kOff = {"Off", "Non", "Aus", "No", "No"};
const TbrbText kNextStart = {"next start", "au prochain démarrage", "beim nächsten Start",
                             "al próximo inicio", "al prossimo avvio"};
const TbrbText kNote = {"* applies at the next start", "* au prochain démarrage",
                        "* beim nächsten Start", "* al próximo inicio", "* al prossimo avvio"};
const TbrbText kKeys = {"L R  tab   ·   D-pad  row, change   ·   A  choose   ·   Y  save   ·   B  close",
                        "L R  onglet   ·   croix  ligne, changer   ·   A  choisir   ·   Y  enregistrer   ·   B  fermer",
                        "L R  Reiter   ·   Steuerkreuz  Zeile, ändern   ·   A  wählen   ·   Y  speichern   ·   B  schließen",
                        "L R  pestaña   ·   cruceta  fila, cambiar   ·   A  elegir   ·   Y  guardar   ·   B  cerrar",
                        "L R  scheda   ·   croce  riga, cambia   ·   A  scegli   ·   Y  salva   ·   B  chiudi"};
const TbrbText kSaved = {"Saved to tbrb.toml", "Enregistré dans tbrb.toml", "In tbrb.toml gespeichert",
                         "Guardado en tbrb.toml", "Salvato in tbrb.toml"};
const TbrbText kEmpty = {"(empty)", "(vide)", "(leer)", "(vacío)", "(vuoto)"};
const TbrbText kPressA = {"press A", "appuyez sur A", "A drücken", "pulsa A", "premi A"};
const TbrbText kInSong = {"in a song", "en chanson", "im Song", "en una canción", "in un brano"};
const TbrbText kMenus = {"menus", "menus", "Menüs", "menús", "menu"};
const TbrbText kAllSettings = {"All settings", "Tous les réglages", "Alle Einstellungen",
                               "Todos los ajustes", "Tutte le impostazioni"};
const TbrbText kThreadsTab = {"Threads", "Threads", "Threads", "Hilos", "Thread"};
const TbrbText kFullListOpen = {"The SDK's full list is open.   + : back to the debug menu",
                                "La liste complète du SDK est ouverte.   + : retour au menu",
                                "Die vollständige SDK-Liste ist offen.   + : zurück zum Menü",
                                "La lista completa del SDK está abierta.   + : volver al menú",
                                "L'elenco completo dell'SDK è aperto.   + : torna al menu"};

// ---- The tabs and their groups ----------------------------------------------------------------

enum class TabId {
  kPerformance, kThreads, kGraphics, kAudio, kControls, kGame, kDiagnostics, kAdvanced, kAll
};

// Sections drawn by the menu itself inside a group, before its settings.
enum class Section { kNone, kLive, kCores, kStatusMonitor, kMic, kDlc, kDiscord, kCounters, kFullList, kInstruments };

struct Group {
  TbrbText title;
  Section section;
  std::vector<const char*> names;
};

struct Tab {
  TabId id;
  TbrbText title;
  TbrbText blurb;
  std::vector<Group> groups;
};

const std::vector<Tab>& Tabs() {
  static const std::vector<Tab> tabs = {
      {TabId::kPerformance,
       {"Performance", "Performances", "Leistung", "Rendimiento", "Prestazioni"},
       {"How fast the game runs. The port never changes the console's clocks: raise them with a "
        "clock tool if you want (see the README).",
        "La vitesse du jeu. Le port ne change jamais les fréquences de la console : augmentez-les "
        "avec un outil de fréquences si vous le souhaitez (voir le README).",
        "Wie schnell das Spiel läuft. Der Port ändert nie die Taktraten der Konsole: Erhöhe sie bei "
        "Bedarf mit einem Takt-Tool (siehe README).",
        "La velocidad del juego. El port nunca cambia los relojes de la consola: súbelos con una "
        "herramienta de relojes si quieres (mira el README).",
        "La velocità del gioco. Il port non cambia mai le frequenze della console: aumentale con uno "
        "strumento apposito se vuoi (vedi il README)."},
       {
           {{"Live", "En direct", "Live", "En vivo", "In tempo reale"}, Section::kLive, {}},
           {{"Frame rate", "Fréquence d'images", "Bildrate", "Fotogramas", "Frequenza"},
            Section::kNone,
            {"tbrb_full_rate_venue", "tbrb_full_rate_venue_fallback", "tbrb_full_rate_venue_late_ms"}},
           {{"CPU and GPU", "CPU et GPU", "CPU und GPU", "CPU y GPU", "CPU e GPU"},
            Section::kCores,
            {"tbrb_core3_audio", "tbrb_core3_xma", "tbrb_cpu_layout", "tbrb_switch_gpu_boost"}},
           {{"3D scene", "Scène 3D", "3D-Szene", "Escena 3D", "Scena 3D"},
            Section::kNone,
            {"tbrb_native_msaa_as_samples"}},
           {{"Shaders", "Shaders", "Shader", "Shaders", "Shader"},
            Section::kNone,
            {"tbrb_precompile_shaders", "tbrb_native_async_pipelines"}},
           {{"Status Monitor", "Status Monitor", "Status Monitor", "Status Monitor", "Status Monitor"},
            Section::kStatusMonitor,
            {"tbrb_saltynx"}},
           {{"Measurements", "Mesures", "Messungen", "Mediciones", "Misure"},
            Section::kNone,
            {"tbrb_native_gpu_profile"}},
       }},
      {TabId::kThreads,
       kThreadsTab,
       {"Each thread's CPU over the last second, as % of one core (the console has three for the "
        "game), with its priority (lower runs first) and the cores it may use.",
        "Le CPU de chaque thread sur la dernière seconde, en % d'un cœur (la console en a trois "
        "pour le jeu), avec sa priorité (plus bas passe d'abord) et les cœurs qu'il peut utiliser.",
        "Die CPU jedes Threads in der letzten Sekunde, in % eines Kerns (die Konsole hat drei für "
        "das Spiel), mit seiner Priorität (niedriger läuft zuerst) und den erlaubten Kernen.",
        "La CPU de cada hilo en el último segundo, en % de un núcleo (la consola tiene tres para el "
        "juego), con su prioridad (más baja va primero) y los núcleos que puede usar.",
        "La CPU di ogni thread nell'ultimo secondo, in % di un core (la console ne ha tre per il "
        "gioco), con la sua priorità (più bassa passa prima) e i core che può usare."},
       {}},
      {TabId::kGraphics,
       {"Graphics", "Graphismes", "Grafik", "Gráficos", "Grafica"},
       {"The renderer's quality settings and tests.",
        "Les réglages de qualité du rendu et les tests.",
        "Die Qualitätseinstellungen des Renderers und Tests.",
        "Los ajustes de calidad del renderizador y las pruebas.",
        "Le impostazioni di qualità del renderer e i test."},
       {
           {{"Quality", "Qualité", "Qualität", "Calidad", "Qualità"},
            Section::kNone,
            {"tbrb_native_max_anisotropy", "tbrb_native_msaa", "tbrb_native_scene_upscale",
             "tbrb_native_scene_cas", "tbrb_native_scene_cas_sharpness", "tbrb_native_depth24",
             "tbrb_renderer"}},
           {{"Tests", "Tests", "Tests", "Pruebas", "Test"},
            Section::kNone,
            {"tbrb_native_skip_bloom", "tbrb_native_skip_shadows"}},
       }},
      {TabId::kAudio,
       {"Audio", "Audio", "Audio", "Audio", "Audio"},
       {"The sound: how the songs' audio is fed, and what the microphone gets.",
        "Le son : alimentation de l'audio des chansons, et ce que reçoit le micro.",
        "Der Ton: die Zufuhr des Song-Audios und was das Mikrofon empfängt.",
        "El sonido: cómo se alimenta el audio de las canciones y lo que recibe el micrófono.",
        "Il suono: come viene fornito l'audio dei brani e cosa riceve il microfono."},
       {
           {{"Microphone", "Micro", "Mikrofon", "Micrófono", "Microfono"}, Section::kMic, {}},
           {{"Song audio", "Audio des chansons", "Song-Audio", "Audio de las canciones",
             "Audio dei brani"},
            Section::kNone,
            {"tbrb_audio_poll_60hz", "tbrb_audio_thread_priority", "tbrb_music_refill_after_mix",
             "tbrb_song_stream_catchup"}},
       }},
      {TabId::kControls,
       {"Controls", "Commandes", "Steuerung", "Controles", "Comandi"},
       {"Fine-tuning of the buttons. The instrument, the layouts, Auto Strum, the whammy bar and "
        "vibration are in SETTINGS > Controls.",
        "Réglages fins des boutons. L'instrument, les dispositions, le grattage auto, le vibrato et "
        "la vibration sont dans RÉGLAGES > Commandes.",
        "Feineinstellungen der Tasten. Instrument, Belegungen, Auto-Anschlag, Tremolo und Vibration "
        "sind unter EINSTELLUNGEN > Steuerung.",
        "Ajustes finos de los botones. El instrumento, los esquemas, el Rasgueo automático, la "
        "barra de vibrato y la vibración están en AJUSTES > Controles.",
        "Regolazioni fini dei tasti. Strumento, schemi, pennata automatica, leva del tremolo e "
        "vibrazione sono in IMPOSTAZIONI > Comandi."},
       {
           {{"Guitar", "Guitare", "Gitarre", "Guitarra", "Chitarra"},
            Section::kNone,
            {"tbrb_chord_window_ms", "tbrb_chord_limit_ms", "tbrb_map_strum_up",
             "tbrb_map_strum_down"}},
           {{"Several players", "Plusieurs joueurs", "Mehrere Spieler", "Varios jugadores",
             "Più giocatori"},
            Section::kNone,
            {"tbrb_instruments"}},
           {{"Real guitars and drums", "Vraies guitares et batteries", "Echte Gitarren und Schlagzeuge",
             "Guitarras y baterías reales", "Chitarre e batterie vere"},
            Section::kInstruments,
            {"tbrb_usb_instruments", "tbrb_usb_first_player", "tbrb_real_instruments"}},
           {{"Menus", "Menus", "Menüs", "Menús", "Menu"},
            Section::kNone,
            {"input_xbox_layout"}},
       }},
      {TabId::kGame,
       {"Game", "Jeu", "Spiel", "Juego", "Gioco"},
       {"The game itself: what the downloadable content and Discord do, the menus, and this menu.",
        "Le jeu lui-même : ce que font le contenu téléchargeable et Discord, les menus, et ce menu.",
        "Das Spiel selbst: was Zusatzinhalte und Discord tun, die Menüs und dieses Menü.",
        "El propio juego: lo que hacen el contenido descargable y Discord, los menús y este menú.",
        "Il gioco stesso: cosa fanno i contenuti scaricabili e Discord, i menu e questo menu."},
       {
           {{"Downloadable content", "Contenu téléchargeable", "Zusatzinhalte",
             "Contenido descargable", "Contenuti scaricabili"},
            Section::kDlc,
            {"tbrb_dlc_folder", "tbrb_custom_songs_folder"}},
           {{"Discord", "Discord", "Discord", "Discord", "Discord"}, Section::kDiscord, {}},
           {{"Menus", "Menus", "Menüs", "Menús", "Menu"},
            Section::kNone,
            {"tbrb_settings_menu", "tbrb_offline_menus"}},
           {{"This menu", "Ce menu", "Dieses Menü", "Este menú", "Questo menu"},
            Section::kNone,
            {"tbrb_menu_color", "tbrb_menu_opacity"}},
       }},
      {TabId::kDiagnostics,
       {"Diagnostics", "Diagnostic", "Diagnose", "Diagnóstico", "Diagnostica"},
       {"What the port writes to its logs (logs/ next to tbrb.nro), and live counters.",
        "Ce que le port écrit dans ses journaux (logs/ à côté de tbrb.nro), et des compteurs en "
        "direct.",
        "Was der Port in seine Protokolle schreibt (logs/ neben tbrb.nro), und Live-Zähler.",
        "Lo que el port escribe en sus registros (logs/ junto a tbrb.nro), y contadores en vivo.",
        "Cosa scrive il port nei suoi log (logs/ accanto a tbrb.nro), e contatori in tempo reale."},
       {
           {{"Live counters", "Compteurs en direct", "Live-Zähler", "Contadores en vivo",
             "Contatori in tempo reale"},
            Section::kCounters,
            {}},
           {{"Logs", "Journaux", "Protokolle", "Registros", "Log"},
            Section::kNone,
            {"tbrb_diagnostics", "tbrb_slow_frame_log_ms", "tbrb_stack_sampling"}},
           {{"Renderer traces", "Traces du rendu", "Renderer-Traces", "Trazas del renderizador",
             "Tracce del renderer"},
            Section::kNone,
            {"tbrb_native_format_log", "tbrb_native_swap_log", "tbrb_native_rt_trace",
             "tbrb_native_texture_trace", "tbrb_native_texture_trace_addr",
             "tbrb_native_texture_trace_every", "tbrb_native_gpu_profile_every",
             "tbrb_native_gpu_profile_slow_ms"}},
       }},
      {TabId::kAdvanced,
       {"Advanced", "Avancé", "Erweitert", "Avanzado", "Avanzate"},
       {"For testing only: settings that change how the port works inside. The defaults are the "
        "tested ones.",
        "Pour les tests uniquement : des réglages qui changent le fonctionnement interne du port. "
        "Les valeurs par défaut sont celles testées.",
        "Nur für Tests: Einstellungen, die das Innere des Ports ändern. Die Standardwerte sind die "
        "getesteten.",
        "Solo para pruebas: ajustes que cambian cómo funciona el port por dentro. Los valores por "
        "defecto son los probados.",
        "Solo per i test: impostazioni che cambiano il funzionamento interno del port. I valori "
        "predefiniti sono quelli testati."},
       {}},
      {TabId::kAll,
       kAllSettings,
       {"The SDK's own list of every setting, the port's and the SDK's, by folder (what this key "
        "opened up to 1.0.0). It opens in its own window, in English.",
        "La liste du SDK de tous les réglages, ceux du port et ceux du SDK, par dossier (ce que "
        "cette touche ouvrait jusqu'à la 1.0.0). Elle s'ouvre dans sa propre fenêtre, en anglais.",
        "Die Liste des SDK mit allen Einstellungen, denen des Ports und des SDK, nach Ordnern (was "
        "diese Taste bis 1.0.0 öffnete). Sie öffnet sich in einem eigenen Fenster, auf Englisch.",
        "La lista del SDK con todos los ajustes, los del port y los del SDK, por carpetas (lo que "
        "abría este atajo hasta la 1.0.0). Se abre en su propia ventana, en inglés.",
        "L'elenco dell'SDK di tutte le impostazioni, del port e dell'SDK, per cartella (ciò che "
        "apriva questo tasto fino alla 1.0.0). Si apre in una finestra a parte, in inglese."},
       {{{"Settings file", "Fichier de réglages", "Einstellungsdatei", "Archivo de ajustes",
          "File delle impostazioni"},
         Section::kFullList,
         {}}}},
  };
  return tabs;
}

// Set in the game's own SETTINGS menu (tbrb_settings_menu.cpp), so not in this menu (1.1.0: the
// player's options moved there). tbrb_instruments stays here for several players.
const std::set<std::string>& InSettingsMenu() {
  static const std::set<std::string> names = {
      "tbrb_frame_vblanks_handheld", "tbrb_frame_vblanks_docked", "tbrb_native_scene_scale",
      "tbrb_native_scene_dynamic", "tbrb_display_gamma", "tbrb_display_saturation",
      "tbrb_display_sharpness", "tbrb_switch_prompts", "tbrb_volume", "tbrb_mic", "tbrb_language",
      "tbrb_controls", "tbrb_map_green", "tbrb_map_red", "tbrb_map_yellow", "tbrb_map_blue",
      "tbrb_map_orange", "tbrb_map_overdrive", "tbrb_auto_strum", "tbrb_whammy",
      "tbrb_drum_controls", "tbrb_rumble", "tbrb_rumble_strength", "tbrb_player_name",
      "tbrb_update_check", "tbrb_discord", "tbrb_discord_icon", "tbrb_dlc", "tbrb_custom_songs", "tbrb_cpu_cores",
      "tbrb_theater_sfx", "tbrb_theater_crowd", "tbrb_theater_awake", "tbrb_menu_back_b",
      "tbrb_chart_strum"};
  return names;
}

std::set<std::string> NamedSettings() {
  std::set<std::string> named;
  for (const Tab& t : Tabs()) {
    for (const Group& g : t.groups) {
      for (const char* n : g.names) named.insert(n);
    }
  }
  return named;
}

rex::cvar::FlagEntry* Find(const std::string& name) {
  for (auto& e : rex::cvar::GetRegistry()) {
    if (e.name == name) return &e;
  }
  return nullptr;
}

// ---- Fonts ------------------------------------------------------------------------------------

// The rows' font and the smaller text's, for a 720-line and a 1080-line display (the drawer's atlas
// is made once, so each size is baked as it is drawn).
ImFont* g_font_main[2] = {};
ImFont* g_font_small[2] = {};
constexpr float kMainSize[2] = {22.0f, 33.0f};
constexpr float kSmallSize[2] = {18.0f, 27.0f};

// ---- Colours ----------------------------------------------------------------------------------

const ImVec4 kText(0.97f, 0.93f, 0.84f, 1.0f);       // warm cream
const ImVec4 kTextDim(0.72f, 0.66f, 0.62f, 1.0f);
const ImVec4 kGood(0.47f, 0.86f, 0.42f, 1.0f);
const ImVec4 kWarn(0.99f, 0.70f, 0.22f, 1.0f);
const ImVec4 kBad(0.96f, 0.34f, 0.30f, 1.0f);
const ImVec4 kBlack(0.075f, 0.035f, 0.085f, 1.0f);   // deep purple, the game's menus

struct Theme {
  ImVec4 accent, dim, dark, panel, pending;
};
Theme g_theme;
bool g_rainbow = false;
float g_hue = 0.0f;

ImVec4 Hue(float h) {
  ImVec4 c(0, 0, 0, 1);
  ImGui::ColorConvertHSVtoRGB(h - std::floor(h), 0.72f, 0.97f, c.x, c.y, c.z);
  return c;
}

void SetTheme(const std::string& name, double time) {
  struct Named {
    const char* name;
    float r, g, b;
  };
  static const Named kNamed[] = {
      {"orange", 0.96f, 0.55f, 0.12f}, {"yellow", 0.98f, 0.82f, 0.20f}, {"red", 0.95f, 0.32f, 0.28f},
      {"blue", 0.33f, 0.60f, 1.00f},   {"green", 0.38f, 0.86f, 0.46f},  {"pink", 1.00f, 0.47f, 0.76f},
      {"white", 0.93f, 0.92f, 0.90f},
  };
  ImVec4 a(0.96f, 0.55f, 0.12f, 1.0f);
  g_rainbow = name == "rainbow";
  if (g_rainbow) {
    g_hue = float(std::fmod(time / 12.0, 1.0));
    a = Hue(g_hue);
  } else {
    for (const Named& n : kNamed) {
      if (name == n.name) a = ImVec4(n.r, n.g, n.b, 1.0f);
    }
  }
  auto mix = [&](float f, const ImVec4& base) {
    return ImVec4(a.x * f + base.x * (1 - f), a.y * f + base.y * (1 - f), a.z * f + base.z * (1 - f),
                  1.0f);
  };
  g_theme.accent = a;
  g_theme.dim = mix(0.50f, kBlack);
  g_theme.dark = mix(0.26f, kBlack);
  g_theme.panel = mix(0.09f, kBlack);
  g_theme.pending = ImVec4(a.x * 0.5f + 0.5f, a.y * 0.5f + 0.5f, a.z * 0.5f + 0.45f, 1.0f);
}

ImU32 U32(const ImVec4& c, float alpha = 1.0f) {
  return ImGui::GetColorU32(ImVec4(c.x, c.y, c.z, c.w * alpha));
}

// ---- State shared with the shortcut -----------------------------------------------------------

class DebugMenu;
DebugMenu* g_menu = nullptr;
rex::ui::ImGuiDrawer* g_drawer = nullptr;
std::filesystem::path g_config_path;
std::unique_ptr<rex::ui::SettingsDialog> g_full_list;  // the SDK's list, from the last tab
// Each "next start" setting's value when the game started, to show a change waiting for it.
std::map<std::string, std::string> g_values_at_start;

#ifdef __SWITCH__
// The clock a module runs at now (clkrst), 0 when it cannot be read; as switch_apm.h does.
uint32_t ClockHz(PcvModuleId module) {
  uint32_t hz = 0;
  if (R_FAILED(clkrstInitialize())) return 0;
  ClkrstSession session = {};
  if (R_SUCCEEDED(clkrstOpenSession(&session, module, 3))) {
    if (R_FAILED(clkrstGetClockRate(&session, &hz))) hz = 0;
    clkrstCloseSession(&session);
  }
  clkrstExit();
  return hz;
}
#endif

// The system keyboard for a text setting; false if cancelled.
bool AskText(const std::string& label, const std::string& current, std::string* out) {
#ifdef __SWITCH__
  SwkbdConfig kbd;
  if (R_FAILED(swkbdCreate(&kbd, 0))) {
    REXLOG_WARN("debug menu: the keyboard could not be opened");
    return false;
  }
  swkbdConfigMakePresetDefault(&kbd);
  swkbdConfigSetHeaderText(&kbd, label.c_str());
  swkbdConfigSetStringLenMax(&kbd, 200);
  swkbdConfigSetInitialText(&kbd, current.c_str());
  char text[256] = {};
  const Result rc = swkbdShow(&kbd, text, sizeof(text));
  swkbdClose(&kbd);
  if (R_FAILED(rc)) return false;
  *out = text;
  return true;
#else
  (void)label;
  (void)current;
#if defined(TBRB_PC_TEST)
  if (const char* v = std::getenv("TBRB_TEST_KEYBOARD")) {
    *out = v;
    return true;
  }
#endif
  return false;
#endif
}

bool Pressed(ImGuiKey a, ImGuiKey b = ImGuiKey_None, ImGuiKey c = ImGuiKey_None, bool repeat = true) {
  return ImGui::IsKeyPressed(a, repeat) || (b != ImGuiKey_None && ImGui::IsKeyPressed(b, repeat)) ||
         (c != ImGuiKey_None && ImGui::IsKeyPressed(c, repeat));
}

// ---- The menu ---------------------------------------------------------------------------------

class DebugMenu final : public rex::ui::ImGuiDialog {
 public:
  explicit DebugMenu(rex::ui::ImGuiDrawer* drawer) : rex::ui::ImGuiDialog(drawer) {
    REXLOG_INFO("debug menu: opened (language {})", TbrbUiLanguage());
    rex::ui::SetGameInputBlocked(true);
    row_.fill(-1);
#if defined(TBRB_PC_TEST)
    // PC test: the menu's texts as shown in this language.
    for (const Tab& t : Tabs()) {
      std::string first;
      for (const Group& g : t.groups) {
        if (!g.names.empty()) {
          const TbrbSettingText* text = TbrbFindSettingText(g.names[0]);
          first = text ? TbrbTr(text->label) : g.names[0];
          break;
        }
      }
      REXLOG_INFO("debug menu test: tab \"{}\" first \"{}\"", TbrbTr(t.title), first);
    }
#endif
  }
  void BeginClose() {
    if (state_ == State::kClosing) return;
    g_full_list.reset();
    state_ = State::kClosing;
  }

 protected:
  void OnClose() override {
    rex::ui::SetGameInputBlocked(false);
    if (g_menu == this) g_menu = nullptr;
    REXLOG_INFO("debug menu: closed");
  }

  void OnDraw(ImGuiIO& io) override;

 private:
  enum class State { kOpening, kOpen, kClosing };
  enum class Kind { kCaption, kInfo, kLive, kSetting, kAction, kThread };
  enum Action { kActionFullList = 1, kActionSave };
  struct Row {
    Kind kind;
    std::string text;                       // caption, info line, action label
    ImVec4 color = kTextDim;                // info line
    rex::cvar::FlagEntry* entry = nullptr;  // setting
    int action = 0;
    std::string help;                       // action or thread row
    size_t thread = 0;                      // thread row
  };

  bool Selectable(const Row& r) const {
    return r.kind == Kind::kSetting || r.kind == Kind::kAction || r.kind == Kind::kThread;
  }

  void Sample();
  std::vector<Row> BuildRows(const Tab& tab);
  void AddSection(std::vector<Row>& rows, Section section);
  void Change(rex::cvar::FlagEntry& e, int step, bool confirm);
  void DoAction(int action);
  void Save();
  bool AnyButtonDown() const;
  float RowHeight(const Row& r) const;
  void DrawHeader(float width);
  void DrawTabs(float width);
  void DrawRows(std::vector<Row>& rows, float height);
  void DrawLive(ImDrawList* dl, ImVec2 p, float width, float height);
  void DrawThreadRow(ImDrawList* dl, ImVec2 p, float width, float height, const TbrbPerfThread& t,
                     bool selected);
  void DrawFooter(const std::string& help, bool note, float height);
  float FooterHeight(float width) const;
  std::string ValueText(const rex::cvar::FlagEntry& e) const;
  static std::string Label(const rex::cvar::FlagEntry& e);
  static std::string Help(const rex::cvar::FlagEntry& e);

  State state_ = State::kOpening;
  int tab_ = 0;
  std::array<int, 16> row_{};
  bool scroll_to_row_ = true;
  float main_size_ = 22.0f, small_size_ = 18.0f;
  ImFont* small_font_ = nullptr;
  std::chrono::steady_clock::time_point sampled_{}, clocks_read_{}, saved_{};
  TbrbPerfSnapshot perf_{};
  std::vector<float> history_;
  uint64_t last_full_ = 0, last_engine_ = 0;
  double venue_share_ = -1.0;
  double main_cpu_ = -1.0;
  [[maybe_unused]] double cpu_mhz_ = 0, gpu_mhz_ = 0, mem_mhz_ = 0, committed_mb_ = 0;
  std::string editing_;  // a text setting edited on the PC (ImGui's input box)
  char edit_buf_[256] = {};
};

// Live numbers, sampled twice a second.
void DebugMenu::Sample() {
  const auto now = std::chrono::steady_clock::now();
  history_ = TbrbPerfFrameHistory(150);
  if (now - sampled_ < std::chrono::milliseconds(500)) return;
  sampled_ = now;
  perf_ = TbrbPerfSample();
  main_cpu_ = -1.0;
  for (const TbrbPerfThread& t : perf_.threads) {
    if (t.name.rfind("Main XThread", 0) == 0) main_cpu_ = t.cpu;
  }
  uint64_t full = 0, engine = 0;
  TbrbWorldRateCounts(&full, &engine);
  const uint64_t df = full - last_full_, de = engine - last_engine_;
  if (last_full_ || last_engine_) {
    if (df + de) venue_share_ = double(df) / double(df + de);
    else if (!TbrbInSong()) venue_share_ = -1.0;
  }
  last_full_ = full;
  last_engine_ = engine;
#ifdef __SWITCH__
  if (now - clocks_read_ > std::chrono::seconds(2)) {
    clocks_read_ = now;
    cpu_mhz_ = ClockHz(PcvModuleId_CpuBus) / 1e6;
    gpu_mhz_ = ClockHz(PcvModuleId_GPU) / 1e6;
    mem_mhz_ = ClockHz(PcvModuleId_EMC) / 1e6;
  }
  committed_mb_ = double(RexGmCommittedBytes()) / (1024.0 * 1024.0);
#endif
}

std::string DebugMenu::Label(const rex::cvar::FlagEntry& e) {
  if (const TbrbSettingText* t = TbrbFindSettingText(e.name)) return TbrbTr(t->label);
  const size_t bar = e.description.find('|');
  return bar == std::string::npos ? e.name : e.description.substr(0, bar);
}

std::string DebugMenu::Help(const rex::cvar::FlagEntry& e) {
  if (const TbrbSettingText* t = TbrbFindSettingText(e.name)) return TbrbTr(t->help);
  const size_t bar = e.description.find('|');
  return bar == std::string::npos ? e.description : e.description.substr(bar + 1);
}

std::string DebugMenu::ValueText(const rex::cvar::FlagEntry& e) const {
  const std::string current = e.getter();
  switch (e.type) {
    case rex::cvar::FlagType::Boolean:
      return TbrbTr(rex::string::from_string<bool>(current, false) ? kOn : kOff);
    case rex::cvar::FlagType::Double: {
      const double v = std::atof(current.c_str());
      const bool fine = e.constraints.max && e.constraints.min &&
                        *e.constraints.max - *e.constraints.min <= 2.0;
      return fine ? fmt::format("{:.2f}", v) : fmt::format("{:.1f}", v);
    }
    case rex::cvar::FlagType::String:
      if (!e.constraints.allowed_values.empty()) {
        const char* word = TbrbChoiceText(current);
        return word ? word : current;
      }
      if (current.empty()) return TbrbTr(kEmpty);
      if (current.size() > 28) return "…" + current.substr(current.size() - 27);
      return current;
    default:
      if (e.name.find("priority") != std::string::npos) {
        return fmt::format("{:#x}", std::strtoul(current.c_str(), nullptr, 10));
      }
      return current;
  }
}

void DebugMenu::Change(rex::cvar::FlagEntry& e, int step, bool confirm) {
  if (e.lifecycle == rex::cvar::Lifecycle::kInitOnly) return;
  const std::string current = e.getter();
  std::string next = current;
  switch (e.type) {
    case rex::cvar::FlagType::Boolean:
      next = rex::string::from_string<bool>(current, false) ? "false" : "true";
      break;
    case rex::cvar::FlagType::Double: {
      double v = std::atof(current.c_str());
      const bool fine = e.constraints.max && e.constraints.min &&
                        *e.constraints.max - *e.constraints.min <= 2.0;
      v += (fine ? 0.05 : 0.5) * step;
      if (e.constraints.min) v = std::max(v, *e.constraints.min);
      if (e.constraints.max) v = std::min(v, *e.constraints.max);
      next = fmt::format("{:.3f}", v);
      break;
    }
    case rex::cvar::FlagType::String: {
      const auto& opts = e.constraints.allowed_values;
      if (opts.empty()) {
        if (!confirm) return;  // text: the keyboard, on A only
#if defined(__SWITCH__) || defined(TBRB_PC_TEST)
        std::string text;
        if (AskText(Label(e), current, &text)) {
          next = text;
        } else {
#if !defined(__SWITCH__)
          // PC: ImGui's input box (drawn by DrawRows).
          editing_ = e.name;
          std::snprintf(edit_buf_, sizeof(edit_buf_), "%s", current.c_str());
#endif
          return;
        }
#endif
        break;
      }
      int cur = 0;
      for (int i = 0; i < int(opts.size()); ++i) {
        if (opts[size_t(i)] == current) cur = i;
      }
      cur = (cur + step + int(opts.size())) % int(opts.size());
      next = opts[size_t(cur)];
      break;
    }
    default: {  // integers
      long long v = std::atoll(current.c_str());
      const long long lo = e.constraints.min ? (long long)*e.constraints.min : LLONG_MIN;
      const long long hi = e.constraints.max ? (long long)*e.constraints.max : LLONG_MAX;
      const long long span = (e.constraints.min && e.constraints.max) ? hi - lo : 0;
      const long long inc = span > 400 ? 10 : span > 100 ? 5 : 1;
      v = std::clamp(v + inc * step, lo, hi);
      if ((e.type == rex::cvar::FlagType::Uint32 || e.type == rex::cvar::FlagType::Uint64) && v < 0) v = 0;
      next = std::to_string(v);
      break;
    }
  }
  if (next != current) {
    rex::cvar::SetFlagByName(e.name, next);
    REXLOG_INFO("debug menu: {} = {}", e.name, e.getter());
  }
}

void DebugMenu::Save() {
  rex::cvar::SaveConfig(g_config_path);
  saved_ = std::chrono::steady_clock::now();
  REXLOG_INFO("debug menu: settings saved to {}", g_config_path.string());
}

void DebugMenu::DoAction(int action) {
  if (action == kActionSave) {
    Save();
  } else if (action == kActionFullList) {
    if (!g_full_list) {
      g_full_list = std::make_unique<rex::ui::SettingsDialog>(g_drawer, g_config_path);
      REXLOG_INFO("debug menu: the SDK's full list opened");
    } else {
      g_full_list.reset();
    }
  }
}

bool DebugMenu::AnyButtonDown() const {
  static const ImGuiKey kKeys[] = {
      ImGuiKey_GamepadFaceDown, ImGuiKey_GamepadFaceRight, ImGuiKey_GamepadFaceUp,
      ImGuiKey_GamepadFaceLeft, ImGuiKey_GamepadDpadUp,    ImGuiKey_GamepadDpadDown,
      ImGuiKey_GamepadDpadLeft, ImGuiKey_GamepadDpadRight, ImGuiKey_GamepadL1,
      ImGuiKey_GamepadR1,       ImGuiKey_GamepadL2,        ImGuiKey_GamepadR2,
      ImGuiKey_GamepadStart,    ImGuiKey_GamepadBack,      ImGuiKey_Escape,
      ImGuiKey_Enter,           ImGuiKey_F4};
  for (ImGuiKey k : kKeys) {
    if (ImGui::IsKeyDown(k)) return true;
  }
  return false;
}

// The rows of a tab: each group's caption, its live section, its settings.
std::vector<DebugMenu::Row> DebugMenu::BuildRows(const Tab& tab) {
  std::vector<Row> rows;
  if (tab.id == TabId::kThreads) {
    if (!perf_.threads_available) {
      static const TbrbText kNone = {"No thread list on this build.", "Pas de liste de threads ici.",
                                     "Keine Thread-Liste hier.", "Sin lista de hilos aquí.",
                                     "Nessun elenco dei thread qui."};
      rows.push_back({Kind::kInfo, TbrbTr(kNone)});
      return rows;
    }
    static const TbrbText kTotal = {"All threads: %.0f%% of one core (300%% = the game's three cores)",
                                    "Tous les threads : %.0f %% d'un cœur (300 %% = les trois cœurs du jeu)",
                                    "Alle Threads: %.0f %% eines Kerns (300 %% = die drei Kerne des Spiels)",
                                    "Todos los hilos: %.0f %% de un núcleo (300 %% = los tres núcleos del juego)",
                                    "Tutti i thread: %.0f%% di un core (300%% = i tre core del gioco)"};
    static const TbrbText kHelp = {
        "CPU: the thread's share of one core over the last second. Priority: lower runs first "
        "(0x2C renderer, 0x2D audio, 0x3A-0x3B the game). Cores: the cores it may run on.",
        "CPU : la part d'un cœur prise par le thread sur la dernière seconde. Priorité : plus bas "
        "passe d'abord (0x2C rendu, 0x2D audio, 0x3A-0x3B le jeu). Cœurs : ceux qu'il peut "
        "utiliser.",
        "CPU: der Anteil des Threads an einem Kern in der letzten Sekunde. Priorität: niedriger "
        "läuft zuerst (0x2C Renderer, 0x2D Audio, 0x3A-0x3B das Spiel). Kerne: die erlaubten "
        "Kerne.",
        "CPU: la parte de un núcleo que usó el hilo en el último segundo. Prioridad: más baja va "
        "primero (0x2C renderizador, 0x2D audio, 0x3A-0x3B el juego). Núcleos: en los que puede "
        "correr.",
        "CPU: la quota di un core usata dal thread nell'ultimo secondo. Priorità: più bassa passa "
        "prima (0x2C renderer, 0x2D audio, 0x3A-0x3B il gioco). Core: quelli su cui può girare."};
    char line[160];
    std::snprintf(line, sizeof(line), TbrbTr(kTotal), perf_.cpu_total);
    rows.push_back({Kind::kInfo, line, kText});
    rows.push_back({Kind::kInfo, TbrbCpuLayoutStatus(), kTextDim});
    for (size_t i = 0; i < perf_.threads.size(); ++i) {
      if (perf_.threads[i].cpu < 0.05 && i >= 12) continue;  // the idle ones after the first dozen
      Row r{Kind::kThread};
      r.thread = i;
      r.help = TbrbTr(kHelp);
      rows.push_back(std::move(r));
    }
    return rows;
  }
  if (tab.id == TabId::kAdvanced) {  // every TBRB setting no tab names, with its own description
    rows.push_back({Kind::kInfo, TbrbTr(tab.blurb)});
    std::vector<rex::cvar::FlagEntry*> list;
    const auto named = NamedSettings();
    for (auto& e : rex::cvar::GetRegistry()) {
      if (e.category.rfind("TBRB/", 0) == 0 && !named.count(e.name) && !InSettingsMenu().count(e.name)) {
        list.push_back(&e);
      }
    }
    std::sort(list.begin(), list.end(), [](auto* a, auto* b) { return a->name < b->name; });
    for (auto* e : list) rows.push_back({Kind::kSetting, {}, kTextDim, e});
    return rows;
  }
  if (tab.id == TabId::kPerformance || tab.id == TabId::kGraphics || tab.id == TabId::kAudio ||
      tab.id == TabId::kControls || tab.id == TabId::kGame) {
    static const TbrbText kMoved = {
        "The player's options are in the game's SETTINGS menu, in the main menu.",
        "Les options du joueur sont dans le menu RÉGLAGES du jeu (menu principal).",
        "Die Spieleroptionen sind im Menü EINSTELLUNGEN des Spiels (Hauptmenü).",
        "Las opciones del jugador están en el menú AJUSTES del juego (menú principal).",
        "Le opzioni del giocatore sono nel menu IMPOSTAZIONI del gioco (menu principale)."};
    rows.push_back({Kind::kInfo, TbrbTr(kMoved), kTextDim});
  }
  for (const Group& g : tab.groups) {
    if (g.section == Section::kLive && ShotMode()) continue;  // no PC test numbers in a picture
    rows.push_back({Kind::kCaption, TbrbTr(g.title)});
    AddSection(rows, g.section);
    for (const char* n : g.names) {
      if (auto* e = Find(n)) rows.push_back({Kind::kSetting, {}, kTextDim, e});
    }
  }
  return rows;
}

void DebugMenu::AddSection(std::vector<Row>& rows, Section section) {
  switch (section) {
    case Section::kLive:
      rows.push_back({Kind::kLive});
      break;
    case Section::kCores: {
      static const TbrbText kFour = {"Started with 4 cores: core 3 runs the audio and the shader compiles.",
                                     "Lancé avec 4 cœurs : le cœur 3 fait l'audio et la compilation des shaders.",
                                     "Mit 4 Kernen gestartet: Kern 3 übernimmt Audio und Shader-Kompilierung.",
                                     "Iniciado con 4 núcleos: el núcleo 3 lleva el audio y la compilación de shaders.",
                                     "Avviato con 4 core: il core 3 gestisce l'audio e la compilazione degli shader."};
      static const TbrbText kFourOff = {"Started with 4 cores, set to 3: core 3 is left to the system.",
                                        "Lancé avec 4 cœurs, réglé sur 3 : le cœur 3 reste au système.",
                                        "Mit 4 Kernen gestartet, auf 3 gestellt: Kern 3 bleibt dem System.",
                                        "Iniciado con 4 núcleos, ajustado a 3: el núcleo 3 queda para el sistema.",
                                        "Avviato con 4 core, impostato su 3: il core 3 resta al sistema."};
      static const TbrbText kThree = {"Started with 3 cores. For 4: Sphaira's CPU Cores 4 option, or a forwarder it installs with 4.",
                                      "Lancé avec 3 cœurs. Pour 4 : l'option CPU Cores 4 de Sphaira, ou un forwarder qu'il installe avec 4.",
                                      "Mit 3 Kernen gestartet. Für 4: Sphairas Option CPU Cores 4 oder ein damit installierter Forwarder mit 4.",
                                      "Iniciado con 3 núcleos. Para 4: la opción CPU Cores 4 de Sphaira, o un forwarder que instale con 4.",
                                      "Avviato con 3 core. Per 4: l'opzione CPU Cores 4 di Sphaira, o un forwarder installato con 4."};
      const bool four = TbrbCoresGiven() >= 4;
      rows.push_back({Kind::kInfo, TbrbTr(!four ? kThree : TbrbCore3InUse() ? kFour : kFourOff),
                      four && TbrbCore3InUse() ? kGood : kTextDim});
      break;
    }
    case Section::kStatusMonitor: {
      static const TbrbText kText = {
          "Status Monitor Overlay shows the game's frame rate with SaltyNX and the setting below "
          "(next start).",
          "Status Monitor Overlay affiche la fréquence du jeu avec SaltyNX et le réglage ci-dessous "
          "(au prochain démarrage).",
          "Status Monitor Overlay zeigt die Bildrate mit SaltyNX und der Einstellung unten (ab dem "
          "nächsten Start).",
          "Status Monitor Overlay muestra los fps del juego con SaltyNX y el ajuste de abajo (al "
          "próximo inicio).",
          "Status Monitor Overlay mostra il frame rate con SaltyNX e l'impostazione qui sotto (dal "
          "prossimo avvio)."};
      rows.push_back({Kind::kInfo, TbrbTr(kText)});
      break;
    }
    case Section::kMic:
      for (const std::string& line : TbrbMicLines()) rows.push_back({Kind::kInfo, line});
      break;
    case Section::kDlc: {
      static const TbrbText kFolder = {"Folder: %s", "Dossier : %s", "Ordner: %s", "Carpeta: %s",
                                       "Cartella: %s"};
      static const TbrbText kNotRead = {"(not read: DLC off)", "(non lu : DLC désactivé)",
                                        "(nicht gelesen: DLC aus)", "(sin leer: DLC desactivado)",
                                        "(non letto: DLC disattivati)"};
      static const TbrbText kNone = {"No packages loaded.", "Aucun paquet chargé.",
                                     "Keine Pakete geladen.", "No hay paquetes cargados.",
                                     "Nessun pacchetto caricato."};
      static const TbrbText kSkipped = {"skipped: %s", "ignoré : %s", "übersprungen: %s",
                                        "omitido: %s", "saltato: %s"};
      std::vector<std::string> skipped;
      std::string folder;
      const auto found = TbrbDlcLines(&skipped, &folder);
      char line[512];
      std::snprintf(line, sizeof(line), TbrbTr(kFolder), folder.empty() ? TbrbTr(kNotRead) : folder.c_str());
      rows.push_back({Kind::kInfo, line});
      if (found.empty()) rows.push_back({Kind::kInfo, TbrbTr(kNone)});
      for (const std::string& f : found) {
        const size_t a = f.find('|'), b = f.rfind('|');
        rows.push_back({Kind::kInfo, "•  " + f.substr(0, a) + "  (" + f.substr(b + 1) + " MB)", kText});
      }
      for (const std::string& s : skipped) {
        std::snprintf(line, sizeof(line), TbrbTr(kSkipped), s.c_str());
        rows.push_back({Kind::kInfo, line, kWarn});
      }
      break;
    }
    case Section::kInstruments: {
      static const TbrbText kNone = {"No instrument on USB.", "Aucun instrument USB.",
                                     "Kein Instrument an USB.", "Ningún instrumento por USB.",
                                     "Nessuno strumento USB."};
      const auto found = TbrbUsbInstrumentLines();
      if (found.empty()) rows.push_back({Kind::kInfo, TbrbTr(kNone)});
      for (const std::string& line : found) rows.push_back({Kind::kInfo, "•  " + line, kGood});
      break;
    }
    case Section::kDiscord:
      rows.push_back({Kind::kInfo, TbrbDiscordState()});
      break;
    case Section::kCounters: {
      static const TbrbText kPads = {"Pad reads %llu, auto strums %llu, drum hits %llu",
                                     "Lectures de manette %llu, grattages auto %llu, coups de batterie %llu",
                                     "Controller-Abfragen %llu, Auto-Anschläge %llu, Schlagzeugschläge %llu",
                                     "Lecturas del mando %llu, rasgueos automáticos %llu, golpes de batería %llu",
                                     "Letture del controller %llu, pennate automatiche %llu, colpi di batteria %llu"};
      static const TbrbText kBack = {"B as back: %llu in menus, %llu in the pause menu",
                                     "B pour retour : %llu dans les menus, %llu dans le menu pause",
                                     "B als Zurück: %llu in Menüs, %llu im Pausenmenü",
                                     "B como atrás: %llu en menús, %llu en el menú de pausa",
                                     "B come indietro: %llu nei menu, %llu nel menu di pausa"};
      static const TbrbText kFrames = {"Game frames so far: %llu", "Images du jeu jusqu'ici : %llu",
                                       "Bisherige Spielbilder: %llu",
                                       "Fotogramas del juego hasta ahora: %llu",
                                       "Fotogrammi del gioco finora: %llu"};
      uint64_t polls = 0, strums = 0, back_menu = 0, back_pause = 0;
      TbrbInputCounts(&polls, &strums);
      TbrbBackCounts(&back_menu, &back_pause);
      char line[256];
      std::snprintf(line, sizeof(line), TbrbTr(kPads), (unsigned long long)polls,
                    (unsigned long long)strums, (unsigned long long)TbrbDrumHits());
      rows.push_back({Kind::kInfo, line, kText});
      std::snprintf(line, sizeof(line), TbrbTr(kBack), (unsigned long long)back_menu,
                    (unsigned long long)back_pause);
      rows.push_back({Kind::kInfo, line, kText});
      std::snprintf(line, sizeof(line), TbrbTr(kFrames), (unsigned long long)TbrbGameFrames());
      rows.push_back({Kind::kInfo, line, kText});
      break;
    }
    case Section::kFullList: {
      static const TbrbText kOpen = {"Open the SDK's full list", "Ouvrir la liste complète du SDK",
                                     "Vollständige SDK-Liste öffnen", "Abrir la lista completa del SDK",
                                     "Apri l'elenco completo dell'SDK"};
      static const TbrbText kOpenHelp = {
          "The SDK's own list of every setting, by folder, in English. + comes back here.",
          "La liste du SDK de tous les réglages, par dossier, en anglais. + revient ici.",
          "Die Liste des SDK mit allen Einstellungen, nach Ordnern, auf Englisch. + kehrt hierher "
          "zurück.",
          "La lista del SDK con todos los ajustes, por carpetas, en inglés. + vuelve aquí.",
          "L'elenco dell'SDK di tutte le impostazioni, per cartella, in inglese. + torna qui."};
      static const TbrbText kSave = {"Save to tbrb.toml", "Enregistrer dans tbrb.toml",
                                     "In tbrb.toml speichern", "Guardar en tbrb.toml",
                                     "Salva in tbrb.toml"};
      static const TbrbText kSaveHelp = {
          "Keeps every change for the next start (Y does the same from any tab). Only the changed "
          "lines of tbrb.toml are rewritten; its notes stay.",
          "Garde chaque changement pour le prochain démarrage (Y fait de même depuis n'importe quel "
          "onglet). Seules les lignes modifiées de tbrb.toml sont réécrites ; ses notes restent.",
          "Behält jede Änderung für den nächsten Start (Y tut dasselbe in jedem Reiter). Nur die "
          "geänderten Zeilen von tbrb.toml werden neu geschrieben; die Notizen bleiben.",
          "Guarda cada cambio para el próximo inicio (Y hace lo mismo desde cualquier pestaña). Solo "
          "se reescriben las líneas cambiadas de tbrb.toml; sus notas se quedan.",
          "Conserva ogni modifica per il prossimo avvio (Y fa lo stesso da qualsiasi scheda). Solo "
          "le righe cambiate di tbrb.toml vengono riscritte; le note restano."};
      Row save{Kind::kAction, TbrbTr(kSave)};
      save.action = kActionSave;
      save.help = TbrbTr(kSaveHelp);
      rows.push_back(std::move(save));
      Row open{Kind::kAction, TbrbTr(kOpen)};
      open.action = kActionFullList;
      open.help = TbrbTr(kOpenHelp);
      rows.push_back(std::move(open));
      break;
    }
    case Section::kNone:
      break;
  }
}

float DebugMenu::RowHeight(const Row& r) const {
  switch (r.kind) {
    case Kind::kCaption: return std::floor(main_size_ * 1.7f);
    case Kind::kInfo: return std::floor(small_size_ * 1.4f);
    case Kind::kLive: return std::floor(main_size_ * 1.45f + small_size_ * 1.35f * 3.0f + main_size_ * 0.5f);
    case Kind::kThread: return std::floor(small_size_ * 1.55f);
    default: return std::floor(main_size_ * 1.75f);
  }
}

void DebugMenu::OnDraw(ImGuiIO& io) {
  // Closing: nothing drawn; the game gets its controllers back once every button is up (the + or B
  // that closed the menu too), so none of them reaches the game.
  if (state_ == State::kClosing) {
    if (!AnyButtonDown()) Close();  // OnClose gives the controllers back
    return;
  }
  if (state_ == State::kOpening && !AnyButtonDown()) state_ = State::kOpen;
  Sample();
  SetTheme(REXCVAR_GET(tbrb_menu_color), ImGui::GetTime());

  // The SDK's full list: drawn by itself; + (or Escape) comes back here.
  if (g_full_list) {
    if (state_ == State::kOpen && Pressed(ImGuiKey_GamepadStart, ImGuiKey_Escape, ImGuiKey_None, false)) {
      g_full_list.reset();
      state_ = State::kOpening;  // wait for + to be up
      return;
    }
    const float h = 34.0f;
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y - 8.0f), ImGuiCond_Always,
                            ImVec2(0.5f, 1.0f));
    ImGui::SetNextWindowSize(ImVec2(std::min(io.DisplaySize.x * 0.9f, 900.0f), h), ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(kBlack.x, kBlack.y, kBlack.z, 0.95f));
    ImGui::PushStyleColor(ImGuiCol_Border, g_theme.accent);
    ImGui::PushStyleColor(ImGuiCol_Text, kText);
    if (ImGui::Begin("##tbrb_full_list_hint", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav |
                         ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoSavedSettings)) {
      ImGui::TextUnformatted(TbrbTr(kFullListOpen));
    }
    ImGui::End();
    ImGui::PopStyleColor(3);
    return;
  }

  const int big = io.DisplaySize.y > 900.0f ? 1 : 0;
  ImFont* font = g_font_main[big];
  small_font_ = g_font_small[big];
  float scale = 1.0f;
  if (font) {
    ImGui::PushFont(font, kMainSize[big]);
    main_size_ = kMainSize[big];
    small_size_ = small_font_ ? kSmallSize[big] : main_size_ * 0.82f;
  } else {  // no font of our own: the drawer's pixel font, scaled
    scale = std::max(1.0f, io.DisplaySize.y / 720.0f) * 2.0f;
    main_size_ = ImGui::GetFontSize() * scale;
    small_size_ = main_size_ * 0.85f;
  }
  if (!small_font_) small_font_ = ImGui::GetFont();

  const auto& tabs = Tabs();
  const int tab_count = int(tabs.size());
  std::vector<Row> rows = BuildRows(tabs[size_t(tab_)]);

  // ---- Input (the menu's own; the window takes no ImGui navigation) ----
  const ImGuiKey confirm = io.ConfigNavSwapGamepadButtons ? ImGuiKey_GamepadFaceRight : ImGuiKey_GamepadFaceDown;
  const ImGuiKey cancel = io.ConfigNavSwapGamepadButtons ? ImGuiKey_GamepadFaceDown : ImGuiKey_GamepadFaceRight;
  const ImGuiKey save_key = io.ConfigNavSwapGamepadButtons ? ImGuiKey_GamepadFaceLeft : ImGuiKey_GamepadFaceUp;
  if (state_ == State::kOpen && editing_.empty()) {
    if (Pressed(ImGuiKey_GamepadStart, cancel, ImGuiKey_Escape, false)) {
      if (font) ImGui::PopFont();
      BeginClose();
      return;
    }
    if (Pressed(save_key, ImGuiKey_S, ImGuiKey_None, false)) Save();
    const int before = tab_;
    if (Pressed(ImGuiKey_GamepadL1, ImGuiKey_PageUp, ImGuiKey_None, false)) tab_ = (tab_ + tab_count - 1) % tab_count;
    if (Pressed(ImGuiKey_GamepadR1, ImGuiKey_PageDown, ImGuiKey_None, false)) tab_ = (tab_ + 1) % tab_count;
    if (tab_ != before) {
      rows = BuildRows(tabs[size_t(tab_)]);
      scroll_to_row_ = true;
    }
    int& row = row_[size_t(tab_)];
    const int n = int(rows.size());
    auto selectable = [&](int r) { return r >= 0 && r < n && Selectable(rows[size_t(r)]); };
    bool any = false;
    for (int r = 0; r < n; ++r) any |= selectable(r);
    if (any) {
      if (!selectable(row)) {  // the first selectable row
        int r = std::clamp(row, 0, n - 1);
        for (int g = 0; g < n && !selectable(r); ++g) r = (r + 1) % n;
        row = r;
      }
      if (Pressed(ImGuiKey_GamepadDpadUp, ImGuiKey_GamepadLStickUp, ImGuiKey_UpArrow)) {
        int r = row;
        do r = (r + n - 1) % n; while (!selectable(r));
        row = r;
        scroll_to_row_ = true;
      }
      if (Pressed(ImGuiKey_GamepadDpadDown, ImGuiKey_GamepadLStickDown, ImGuiKey_DownArrow)) {
        int r = row;
        do r = (r + 1) % n; while (!selectable(r));
        row = r;
        scroll_to_row_ = true;
      }
      Row& sel = rows[size_t(row)];
      const bool a = Pressed(confirm, ImGuiKey_Enter, ImGuiKey_None, false);
      if (sel.kind == Kind::kSetting) {
        if (Pressed(ImGuiKey_GamepadDpadLeft, ImGuiKey_GamepadLStickLeft, ImGuiKey_LeftArrow)) Change(*sel.entry, -1, false);
        if (Pressed(ImGuiKey_GamepadDpadRight, ImGuiKey_GamepadLStickRight, ImGuiKey_RightArrow)) Change(*sel.entry, +1, false);
        if (a) Change(*sel.entry, +1, true);
      } else if (sel.kind == Kind::kAction && a) {
        DoAction(sel.action);
        if (g_full_list) {
          if (font) ImGui::PopFont();
          return;
        }
      }
    } else {
      row = -1;
    }
  }

  // ---- The window: centred, the same size on every tab ----
  const float win_w = std::floor(std::min(io.DisplaySize.x * 0.9f, main_size_ * 50.0f));
  const float win_h = std::floor(io.DisplaySize.y * 0.92f);
  const ImVec2 pad(std::floor(main_size_ * 1.0f), std::floor(main_size_ * 0.55f));
  ImGui::SetNextWindowPos(ImVec2(std::floor((io.DisplaySize.x - win_w) * 0.5f),
                                 std::floor((io.DisplaySize.y - win_h) * 0.5f)),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(win_w, win_h), ImGuiCond_Always);
  if (editing_.empty()) ImGui::SetNextWindowFocus();
  const float opacity = float(std::clamp(int(REXCVAR_GET(tbrb_menu_opacity)), 40, 100)) / 100.0f;
  ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(kBlack.x, kBlack.y, kBlack.z, opacity));
  ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
  ImGui::PushStyleColor(ImGuiCol_Border, g_theme.accent);
  ImGui::PushStyleColor(ImGuiCol_Text, kText);
  ImGui::PushStyleColor(ImGuiCol_FrameBg, g_theme.dark);
  ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(kBlack.x, kBlack.y, kBlack.z, 0.98f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 2.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, pad);
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
  const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav |
                                 ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
  if (ImGui::Begin("Pepperland NX debug menu###tbrb_debug_menu", nullptr, flags)) {
    if (!font) ImGui::SetWindowFontScale(scale);
    const float width = ImGui::GetContentRegionAvail().x;
    DrawHeader(width);
    DrawTabs(width);
    // The help of the chosen row (the tab's description when none is chosen).
    std::string help = TbrbTr(tabs[size_t(tab_)].blurb);
    bool note = false;
    const int row = row_[size_t(tab_)];
    if (row >= 0 && row < int(rows.size())) {
      const Row& sel = rows[size_t(row)];
      if (sel.kind == Kind::kSetting) help = Help(*sel.entry);
      else if (!sel.help.empty()) help = sel.help;
    }
    for (const Row& r : rows) {
      note |= r.kind == Kind::kSetting && r.entry->lifecycle == rex::cvar::Lifecycle::kRequiresRestart;
    }
    const float footer = FooterHeight(width);
    const float list_h = std::max(main_size_ * 2.0f, ImGui::GetContentRegionAvail().y - footer);
    ImGui::BeginChild("##rows", ImVec2(0.0f, list_h), ImGuiChildFlags_None,
                      ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoScrollbar);
    if (!font) ImGui::SetWindowFontScale(scale);
    DrawRows(rows, list_h);
    ImGui::EndChild();
    DrawFooter(help, note, footer);
    // PC: a text setting's input box.
    if (!editing_.empty()) {
      ImGui::OpenPopup("##edit");
      if (ImGui::BeginPopupModal("##edit", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar)) {
        if (auto* e = Find(editing_)) ImGui::TextUnformatted(Label(*e).c_str());
        ImGui::SetKeyboardFocusHere();
        if (ImGui::InputText("##text", edit_buf_, sizeof(edit_buf_), ImGuiInputTextFlags_EnterReturnsTrue)) {
          rex::cvar::SetFlagByName(editing_, edit_buf_);
          REXLOG_INFO("debug menu: {} = {}", editing_, edit_buf_);
          editing_.clear();
          ImGui::CloseCurrentPopup();
        } else if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
          editing_.clear();
          ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
      }
    }
  }
  ImGui::End();
  ImGui::PopStyleVar(4);
  ImGui::PopStyleColor(6);
  if (font) ImGui::PopFont();
}

void DebugMenu::DrawHeader(float width) {
  ImDrawList* dl = ImGui::GetWindowDrawList();
  const ImVec2 p = ImGui::GetCursorScreenPos();
  const float h = std::floor(main_size_ * 1.5f);
  const float ty = p.y + (h - main_size_) * 0.5f;
  dl->AddText(ImVec2(p.x, ty), U32(g_theme.accent), "PEPPERLAND NX");
  float x = p.x + ImGui::CalcTextSize("PEPPERLAND NX").x + main_size_ * 0.6f;
#ifdef TBRB_VERSION_STRING
  const std::string sub = std::string(TbrbTr(kTitle)) + "  ·  " + TBRB_VERSION_STRING;
#else
  const std::string sub = TbrbTr(kTitle);
#endif
  dl->AddText(small_font_, small_size_, ImVec2(x, ty + (main_size_ - small_size_) * 0.7f), U32(kTextDim), sub.c_str());
  // Chips at the right: the frame rate and where the game is.
  auto chip = [&](float right, const std::string& text, const ImVec4& color) {
    const ImVec2 ts = small_font_->CalcTextSizeA(small_size_, FLT_MAX, 0.0f, text.c_str());
    const float cw = ts.x + small_size_ * 1.2f, ch = small_size_ * 1.45f;
    const ImVec2 a(right - cw, p.y + (h - ch) * 0.5f), b(right, a.y + ch);
    dl->AddRectFilled(a, b, U32(g_theme.panel), ch * 0.5f);
    dl->AddRect(a, b, U32(color, 0.9f), ch * 0.5f, 0, 1.5f);
    dl->AddText(small_font_, small_size_, ImVec2(a.x + small_size_ * 0.6f, a.y + (ch - small_size_) * 0.5f),
                U32(color), text.c_str());
    return a.x - small_size_ * 0.5f;
  };
  float right = p.x + width;
  right = chip(right, TbrbTr(TbrbInSong() ? kInSong : kMenus), kTextDim);
  if (perf_.frames > 0 && !ShotMode()) {
    const ImVec4 c = perf_.fps >= 29.0 ? kGood : perf_.fps >= 24.0 ? kWarn : kBad;
    chip(right, fmt::format("{:.1f} FPS", perf_.fps), c);
  }
  ImGui::Dummy(ImVec2(width, h));
}

void DebugMenu::DrawTabs(float width) {
  ImDrawList* dl = ImGui::GetWindowDrawList();
  const auto& tabs = Tabs();
  const int count = int(tabs.size());
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float height = std::floor(main_size_ * 1.85f);
  const float hint_w = main_size_ * 1.5f;
  // L and R at the ends, the tabs between them, split by bars.
  auto hint = [&](float x, const char* t) {
    const ImVec2 a(x, origin.y + height * 0.14f), b(x + hint_w, origin.y + height * 0.86f);
    dl->AddRect(a, b, U32(g_theme.dim), 6.0f, 0, 2.0f);
    const ImVec2 ts = ImGui::CalcTextSize(t);
    dl->AddText(ImVec2(a.x + (hint_w - ts.x) * 0.5f, origin.y + (height - ts.y) * 0.5f), U32(kTextDim), t);
  };
  hint(origin.x, "L");
  hint(origin.x + width - hint_w, "R");
  auto name = [&](int i) { return std::string(TbrbTr(tabs[size_t(i)].title)); };
  const float room = width - 2.0f * (hint_w + main_size_ * 0.5f);
  ImFont* f = ImGui::GetFont();
  float size = main_size_, sep = main_size_ * 0.9f, pad = main_size_ * 0.4f;
  auto total_of = [&](ImFont* font, float s, float gap) {
    float total = 0.0f;
    for (int i = 0; i < count; ++i) total += font->CalcTextSizeA(s, FLT_MAX, 0.0f, name(i).c_str()).x + (i ? gap : 0.0f);
    return total;
  };
  if (total_of(f, size, sep) > room) {  // the smaller text's font when they do not fit
    f = small_font_;
    size = small_size_;
    sep = size * 0.9f;
    pad = size * 0.4f;
  }
  // Still too wide (long German names): the tabs scroll with the chosen one in view.
  const float total = total_of(f, size, sep);
  float x = origin.x + hint_w + main_size_ * 0.5f + std::max(0.0f, (room - total) * 0.5f);
  if (total > room) {
    float before = 0.0f;
    for (int i = 0; i < tab_; ++i) before += f->CalcTextSizeA(size, FLT_MAX, 0.0f, name(i).c_str()).x + sep;
    const float chosen = f->CalcTextSizeA(size, FLT_MAX, 0.0f, name(tab_).c_str()).x;
    x -= std::clamp(before + chosen * 0.5f - room * 0.5f, 0.0f, total - room);
  }
  const float clip_l = origin.x + hint_w + main_size_ * 0.3f, clip_r = origin.x + width - hint_w - main_size_ * 0.3f;
  dl->PushClipRect(ImVec2(clip_l, origin.y), ImVec2(clip_r, origin.y + height), true);
  for (int i = 0; i < count; ++i) {
    if (i) {
      dl->AddLine(ImVec2(x + sep * 0.5f, origin.y + height * 0.25f), ImVec2(x + sep * 0.5f, origin.y + height * 0.75f),
                  U32(g_theme.dim), 2.0f);
      x += sep;
    }
    const std::string n = name(i);
    const ImVec2 ts = f->CalcTextSizeA(size, FLT_MAX, 0.0f, n.c_str());
    const ImVec2 a(x - pad, origin.y + height * 0.1f), b(x + ts.x + pad, origin.y + height * 0.9f);
    if (i == tab_) dl->AddRectFilled(a, b, U32(g_theme.accent), 7.0f);
    dl->AddText(f, size, ImVec2(x, origin.y + (height - ts.y) * 0.5f), U32(i == tab_ ? kBlack : kText), n.c_str());
    x += ts.x;
  }
  dl->PopClipRect();
  // The thick line under the tabs (with Rainbow, the hues along it).
  const float ly = origin.y + height + 2.0f;
  if (g_rainbow) {
    constexpr int kParts = 12;
    const float x0 = origin.x - 4.0f, w = width + 8.0f;
    for (int i = 0; i < kParts; ++i) {
      const ImU32 c0 = U32(Hue(g_hue + float(i) / kParts)), c1 = U32(Hue(g_hue + float(i + 1) / kParts));
      dl->AddRectFilledMultiColor(ImVec2(x0 + w * i / kParts, ly), ImVec2(x0 + w * (i + 1) / kParts, ly + 4.0f), c0, c1,
                                  c1, c0);
    }
  } else {
    dl->AddRectFilled(ImVec2(origin.x - 4.0f, ly), ImVec2(origin.x + width + 4.0f, ly + 4.0f), U32(g_theme.accent));
  }
  ImGui::Dummy(ImVec2(width, height + 6.0f + main_size_ * 0.4f));
}

void DebugMenu::DrawRows(std::vector<Row>& rows, float height) {
  ImDrawList* dl = ImGui::GetWindowDrawList();
  const float width = ImGui::GetContentRegionAvail().x;
  const float pad = main_size_ * 0.6f;
  const float value_x = width * 0.56f;
  const float value_w = width - value_x - pad;
  const float arrow_w = main_size_ * 1.4f;
  const int selected = row_[size_t(tab_)];
  // Scroll: the chosen row in the middle where the list allows.
  if (scroll_to_row_) {
    float y = 0.0f, sel_y = 0.0f, sel_h = 0.0f, total = 0.0f;
    for (size_t i = 0; i < rows.size(); ++i) {
      const float h = RowHeight(rows[i]);
      if (int(i) == selected) sel_y = y, sel_h = h;
      y += h;
    }
    total = y;
    float target = sel_y + sel_h * 0.5f - height * 0.5f;
    // Show a group's caption with its first row.
    if (selected > 0 && rows[size_t(selected - 1)].kind == Kind::kCaption) target = std::min(target, sel_y - RowHeight(rows[size_t(selected - 1)]));
    target = std::clamp(target, 0.0f, std::max(0.0f, total - height));
    // From the start of a row, so no row shows cut at the top.
    float start = 0.0f, y2 = 0.0f;
    for (const Row& r : rows) {
      if (y2 > target + 0.5f) break;
      start = y2;
      y2 += RowHeight(r);
    }
    ImGui::SetScrollY(target >= std::max(0.0f, total - height) - 0.5f ? target : start);
    scroll_to_row_ = false;
  }
  for (size_t i = 0; i < rows.size(); ++i) {
    Row& r = rows[i];
    const float h = RowHeight(r);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::PushID(int(i));
    ImGui::InvisibleButton("##row", ImVec2(width, h));
    const bool clicked = ImGui::IsItemClicked() && state_ == State::kOpen;
    ImGui::PopID();
    const bool sel = int(i) == selected;
    if (clicked && Selectable(r)) {
      row_[size_t(tab_)] = int(i);
      if (r.kind == Kind::kSetting) {
        const float mx = ImGui::GetIO().MousePos.x - p.x;
        if (mx >= value_x && mx < value_x + arrow_w) Change(*r.entry, -1, false);
        else if (mx >= value_x + value_w - arrow_w) Change(*r.entry, +1, false);
        else if (sel) Change(*r.entry, +1, true);
      } else if (r.kind == Kind::kAction) {
        DoAction(r.action);
      }
    }
    switch (r.kind) {
      case Kind::kCaption: {
        const float ty = p.y + h - main_size_ * 1.15f;
        dl->AddText(ImVec2(p.x + pad * 0.3f, ty), U32(g_theme.accent), r.text.c_str());
        const float tw = ImGui::CalcTextSize(r.text.c_str()).x;
        const float ly = ty + main_size_ * 0.55f;
        dl->AddLine(ImVec2(p.x + pad * 0.3f + tw + main_size_ * 0.5f, ly), ImVec2(p.x + width, ly), U32(g_theme.dim, 0.7f), 1.5f);
        break;
      }
      case Kind::kInfo:
        dl->PushClipRect(p, ImVec2(p.x + width, p.y + h), true);
        dl->AddText(small_font_, small_size_, ImVec2(p.x + pad * 1.2f, p.y + (h - small_size_) * 0.5f), U32(r.color), r.text.c_str());
        dl->PopClipRect();
        break;
      case Kind::kLive:
        DrawLive(dl, p, width, h);
        break;
      case Kind::kThread:
        if (r.thread < perf_.threads.size()) DrawThreadRow(dl, p, width, h, perf_.threads[r.thread], sel);
        break;
      case Kind::kSetting:
      case Kind::kAction: {
        const ImVec2 a(p.x, p.y + 2.0f), b(p.x + width, p.y + h - 2.0f);
        if (sel) {
          dl->AddRectFilled(a, b, U32(g_theme.dark), 7.0f);
          dl->AddRectFilled(a, ImVec2(a.x + 5.0f, b.y), U32(g_theme.accent), 2.0f);
        } else {
          dl->AddLine(ImVec2(a.x + pad, b.y + 1.0f), ImVec2(b.x - pad, b.y + 1.0f), U32(g_theme.dim, 0.30f), 1.0f);
        }
        const float ty = p.y + (h - main_size_) * 0.5f;
        if (r.kind == Kind::kAction) {
          dl->AddText(ImVec2(p.x + pad * 1.6f, ty), U32(sel ? kText : kTextDim), r.text.c_str());
          std::string value = TbrbTr(kPressA);
          if (r.action == kActionSave && std::chrono::steady_clock::now() - saved_ < std::chrono::seconds(3)) value = TbrbTr(kSaved);
          const ImVec2 vs = ImGui::CalcTextSize(value.c_str());
          dl->AddText(ImVec2(p.x + value_x + (value_w - vs.x) * 0.5f, ty), U32(sel ? g_theme.accent : kTextDim), value.c_str());
          break;
        }
        rex::cvar::FlagEntry& e = *r.entry;
        const bool read_only = e.lifecycle == rex::cvar::Lifecycle::kInitOnly;
        const bool restart = e.lifecycle == rex::cvar::Lifecycle::kRequiresRestart;
        const std::string label = Label(e);
        dl->PushClipRect(ImVec2(p.x, p.y), ImVec2(p.x + value_x - main_size_ * 0.3f, p.y + h), true);
        dl->AddText(ImVec2(p.x + pad * 1.6f, ty), U32(read_only ? kTextDim : sel ? kText : kTextDim, read_only ? 0.6f : 1.0f), label.c_str());
        if (restart) {
          const float lw = ImGui::CalcTextSize(label.c_str()).x;
          dl->AddText(ImVec2(p.x + pad * 1.6f + lw + main_size_ * 0.15f, ty), U32(g_theme.accent), "*");
        }
        dl->PopClipRect();
        const std::string value = ValueText(e);
        auto it = g_values_at_start.find(e.name);
        const bool pending = restart && it != g_values_at_start.end() && it->second != e.getter();
        const ImVec2 vs = ImGui::CalcTextSize(value.c_str());
        const float vx = p.x + value_x + std::max(arrow_w, (value_w - vs.x) * 0.5f);
        const ImVec4 vc = read_only ? kTextDim : pending ? g_theme.pending : sel ? g_theme.accent : kText;
        dl->PushClipRect(ImVec2(p.x + value_x + arrow_w * 0.8f, p.y), ImVec2(p.x + value_x + value_w - arrow_w * 0.8f, p.y + h), true);
        dl->AddText(ImVec2(vx, ty), U32(vc), value.c_str());
        if (pending) {
          const std::string tag = std::string("(") + TbrbTr(kNextStart) + ")";
          dl->AddText(small_font_, small_size_, ImVec2(vx + vs.x + main_size_ * 0.5f, ty + (main_size_ - small_size_) * 0.7f),
                      U32(g_theme.pending, 0.85f), tag.c_str());
        }
        dl->PopClipRect();
        // The arrows for a value the D-pad changes; a text (A opens the keyboard) has none.
        const bool text = e.type == rex::cvar::FlagType::String && e.constraints.allowed_values.empty();
        if (sel && !read_only && !text) {
          const float cy = p.y + h * 0.5f, t = main_size_ * 0.3f;
          const float lx = p.x + value_x + arrow_w * 0.3f, rx = p.x + value_x + value_w - arrow_w * 0.3f;
          dl->AddTriangleFilled(ImVec2(lx, cy), ImVec2(lx + t * 1.3f, cy - t), ImVec2(lx + t * 1.3f, cy + t), U32(g_theme.accent));
          dl->AddTriangleFilled(ImVec2(rx, cy), ImVec2(rx - t * 1.3f, cy - t), ImVec2(rx - t * 1.3f, cy + t), U32(g_theme.accent));
        }
        break;
      }
    }
  }
}

// The live card: the frame rate and frame times with their graph, the venue, GPU and song, the
// clocks, the main thread.
void DebugMenu::DrawLive(ImDrawList* dl, ImVec2 p, float width, float height) {
  const float pad = main_size_ * 0.6f;
  const ImVec2 a(p.x, p.y + 2.0f), b(p.x + width, p.y + height - 4.0f);
  dl->AddRectFilled(a, b, U32(g_theme.panel), 9.0f);
  dl->AddRect(a, b, U32(g_theme.dim, 0.6f), 9.0f, 0, 1.0f);
  // The graph at the right: the last frames' times, the 33.3 ms of 30 fps as a line.
  const float gw = std::floor(width * 0.30f), gx = b.x - pad - gw, gy0 = a.y + pad * 0.7f, gy1 = b.y - pad * 0.7f;
  dl->AddRectFilled(ImVec2(gx, gy0), ImVec2(gx + gw, gy1), U32(kBlack, 0.55f), 5.0f);
  const float top_ms = 66.7f;
  auto y_of = [&](float ms) { return gy1 - (gy1 - gy0) * std::clamp(ms / top_ms, 0.0f, 1.0f); };
  dl->AddLine(ImVec2(gx, y_of(33.3f)), ImVec2(gx + gw, y_of(33.3f)), U32(kGood, 0.45f), 1.0f);
  if (history_.size() >= 2) {
    std::vector<ImVec2> pts;
    const size_t n = history_.size();
    for (size_t i = 0; i < n; ++i) pts.push_back(ImVec2(gx + gw * float(i) / float(n - 1), y_of(history_[i])));
    dl->AddPolyline(pts.data(), int(pts.size()), U32(g_theme.accent), 0, 1.8f);
  }
  // The numbers at the left.
  const float tx = a.x + pad;
  float y = a.y + pad * 0.6f;
  const ImVec4 fps_color = perf_.frames == 0 ? kTextDim : perf_.fps >= 29.0 ? kGood : perf_.fps >= 24.0 ? kWarn : kBad;
  static const TbrbText kFrame = {"frame %.1f ms   p95 %.1f   p99 %.1f   max %.1f",
                                  "image %.1f ms   p95 %.1f   p99 %.1f   max %.1f",
                                  "Bild %.1f ms   p95 %.1f   p99 %.1f   max %.1f",
                                  "fotograma %.1f ms   p95 %.1f   p99 %.1f   máx %.1f",
                                  "fotogramma %.1f ms   p95 %.1f   p99 %.1f   max %.1f"};
  char line[200];
  const std::string fps = perf_.frames ? fmt::format("{:.1f} FPS", perf_.fps) : std::string("— FPS");
  dl->AddText(ImVec2(tx, y), U32(fps_color), fps.c_str());
  std::snprintf(line, sizeof(line), TbrbTr(kFrame), perf_.p50_ms, perf_.p95_ms, perf_.p99_ms, perf_.max_ms);
  const float fx = tx + ImGui::CalcTextSize(fps.c_str()).x + main_size_ * 0.8f;
  dl->PushClipRect(ImVec2(tx, a.y), ImVec2(gx - pad * 0.5f, b.y), true);
  dl->AddText(small_font_, small_size_, ImVec2(fx, y + (main_size_ - small_size_) * 0.7f), U32(kText), line);
  y += main_size_ * 1.45f;
  const float line_h = small_size_ * 1.35f;
  // Venue, GPU, song.
  static const TbrbText kVenue = {"venue at full rate %.0f%%", "décor à pleine fréquence %.0f %%",
                                  "Bühne mit voller Rate %.0f %%", "escenario a velocidad completa %.0f %%",
                                  "scenario a frequenza piena %.0f%%"};
  static const TbrbText kVenueMenus = {"venue: menus", "décor : menus", "Bühne: Menüs", "escenario: menús",
                                       "scenario: menu"};
  static const TbrbText kGpu = {"GPU %.1f ms a frame", "GPU %.1f ms par image", "GPU %.1f ms pro Bild",
                                "GPU %.1f ms por fotograma", "GPU %.1f ms per fotogramma"};
  static const TbrbText kSong = {"song speed %.3f", "vitesse de la chanson %.3f", "Song-Tempo %.3f",
                                 "velocidad de la canción %.3f", "velocità del brano %.3f"};
  std::string l2;
  if (venue_share_ < 0) {
    l2 = TbrbTr(kVenueMenus);
  } else {
    std::snprintf(line, sizeof(line), TbrbTr(kVenue), venue_share_ * 100.0);
    l2 = line;
  }
  if (perf_.gpu_ms >= 0) {
    std::snprintf(line, sizeof(line), TbrbTr(kGpu), perf_.gpu_ms);
    l2 += std::string("   ·   ") + line;
  }
  if (perf_.song_speed >= 0) {
    std::snprintf(line, sizeof(line), TbrbTr(kSong), perf_.song_speed);
    l2 += std::string("   ·   ") + line;
  }
  dl->AddText(small_font_, small_size_, ImVec2(tx, y), U32(venue_share_ >= 0 && venue_share_ < 0.9 ? kWarn : kText), l2.c_str());
  y += line_h;
  // The clocks and memory (the console's), or the PC build.
#ifdef __SWITCH__
  static const TbrbText kClocks = {"CPU %.0f  ·  GPU %.1f  ·  memory %.0f MHz  ·  %.0f MB in use",
                                   "CPU %.0f  ·  GPU %.1f  ·  mémoire %.0f MHz  ·  %.0f Mo utilisés",
                                   "CPU %.0f  ·  GPU %.1f  ·  Speicher %.0f MHz  ·  %.0f MB belegt",
                                   "CPU %.0f  ·  GPU %.1f  ·  memoria %.0f MHz  ·  %.0f MB en uso",
                                   "CPU %.0f  ·  GPU %.1f  ·  memoria %.0f MHz  ·  %.0f MB in uso"};
  std::snprintf(line, sizeof(line), TbrbTr(kClocks), cpu_mhz_, gpu_mhz_, mem_mhz_, committed_mb_);
#else
  static const TbrbText kPc = {"PC test build: no console clocks", "version de test PC : pas de fréquences console",
                               "PC-Testversion: keine Konsolentakte", "versión de prueba de PC: sin relojes de consola",
                               "versione di prova PC: nessuna frequenza della console"};
  std::snprintf(line, sizeof(line), "%s", TbrbTr(kPc));
#endif
  dl->AddText(small_font_, small_size_, ImVec2(tx, y), U32(kTextDim), line);
  y += line_h;
  // The main thread.
  static const TbrbText kMain = {"main thread %.0f%% of a core   ·   %s", "thread principal %.0f %% d'un cœur   ·   %s",
                                 "Hauptthread %.0f %% eines Kerns   ·   %s", "hilo principal %.0f %% de un núcleo   ·   %s",
                                 "thread principale %.0f%% di un core   ·   %s"};
  static const TbrbText kLayout = {"CPU layout: %s", "Répartition CPU : %s", "CPU-Aufteilung: %s",
                                   "Reparto de la CPU: %s", "Ripartizione CPU: %s"};
  const std::string layout = [&] {
    const std::string& v = REXCVAR_GET(tbrb_cpu_layout);
    const char* word = TbrbChoiceText(v);
    std::snprintf(line, sizeof(line), TbrbTr(kLayout), word ? word : v.c_str());
    std::string text = line;
    // The cores the port's threads use (4 only when started with four and set to 4).
    static const TbrbText kCores = {"%d cores", "%d cœurs", "%d Kerne", "%d núcleos", "%d core"};
    std::snprintf(line, sizeof(line), TbrbTr(kCores), TbrbCore3InUse() ? 4 : 3);
    return text + "   ·   " + line;
  }();
  if (main_cpu_ >= 0) {
    std::snprintf(line, sizeof(line), TbrbTr(kMain), main_cpu_, layout.c_str());
  } else {
    std::snprintf(line, sizeof(line), "%s", layout.c_str());
  }
  dl->AddText(small_font_, small_size_, ImVec2(tx, y), U32(main_cpu_ >= 90.0 ? kWarn : kTextDim), line);
  dl->PopClipRect();
}

void DebugMenu::DrawThreadRow(ImDrawList* dl, ImVec2 p, float width, float height, const TbrbPerfThread& t,
                              bool selected) {
  const float pad = main_size_ * 0.6f;
  if (selected) {
    dl->AddRectFilled(ImVec2(p.x, p.y + 1.0f), ImVec2(p.x + width, p.y + height - 1.0f), U32(g_theme.dark), 5.0f);
    dl->AddRectFilled(ImVec2(p.x, p.y + 1.0f), ImVec2(p.x + 4.0f, p.y + height - 1.0f), U32(g_theme.accent), 2.0f);
  }
  const float ty = p.y + (height - small_size_) * 0.5f;
  // The bar: 100% = one whole core.
  const float bar_x = p.x + pad, bar_w = width * 0.22f, bar_h = small_size_ * 0.6f;
  const float by = p.y + (height - bar_h) * 0.5f;
  dl->AddRectFilled(ImVec2(bar_x, by), ImVec2(bar_x + bar_w, by + bar_h), U32(g_theme.panel), bar_h * 0.5f);
  if (t.cpu > 0.0) {
    const float f = float(std::clamp(t.cpu / 100.0, 0.0, 1.0));
    const ImVec4 c = t.cpu >= 90.0 ? kWarn : g_theme.accent;
    dl->AddRectFilled(ImVec2(bar_x, by), ImVec2(bar_x + std::max(bar_h, bar_w * f), by + bar_h), U32(c), bar_h * 0.5f);
  }
  char buf[64];
  if (t.cpu >= 0) std::snprintf(buf, sizeof(buf), "%5.1f%%", t.cpu);
  else std::snprintf(buf, sizeof(buf), "   —");
  const float cx = bar_x + bar_w + pad * 0.6f;
  dl->AddText(small_font_, small_size_, ImVec2(cx, ty), U32(kText), buf);
  const float nx = cx + small_font_->CalcTextSizeA(small_size_, FLT_MAX, 0.0f, "100.0%  ").x;
  const float px = p.x + width * 0.74f;
  dl->PushClipRect(ImVec2(nx, p.y), ImVec2(px - pad * 0.5f, p.y + height), true);
  dl->AddText(small_font_, small_size_, ImVec2(nx, ty), U32(selected ? kText : kTextDim), t.name.c_str());
  dl->PopClipRect();
  std::string right;
  if (t.priority >= 0) right = fmt::format("{:#04x}", t.priority);
  if (t.mask) right += fmt::format("   {}{:#x}", t.core >= 0 ? fmt::format("{} / ", t.core) : std::string(), t.mask);
  dl->AddText(small_font_, small_size_, ImVec2(px, ty), U32(kTextDim), right.c_str());
}

float DebugMenu::FooterHeight(float width) const {
  // The tallest explanation of the tab's rows would be steadier, but a fixed three lines is enough
  // for every explanation here at this width.
  (void)width;
  return small_size_ * 1.3f * 4.0f + main_size_ * 0.5f;
}

void DebugMenu::DrawFooter(const std::string& help, bool note, float height) {
  ImDrawList* dl = ImGui::GetWindowDrawList();
  const float width = ImGui::GetContentRegionAvail().x;
  const ImVec2 p = ImGui::GetCursorScreenPos();
  dl->AddLine(ImVec2(p.x - 4.0f, p.y + main_size_ * 0.2f), ImVec2(p.x + width + 4.0f, p.y + main_size_ * 0.2f),
              U32(g_theme.dim), 2.0f);
  const float line = small_size_ * 1.3f;
  dl->PushClipRect(p, ImVec2(p.x + width, p.y + height - line), true);
  dl->AddText(small_font_, small_size_, ImVec2(p.x + main_size_ * 0.3f, p.y + main_size_ * 0.45f), U32(kTextDim),
              help.c_str(), nullptr, width - main_size_ * 0.6f);
  dl->PopClipRect();
  const float ky = p.y + height - line + (line - small_size_) * 0.5f;
  const bool saved = std::chrono::steady_clock::now() - saved_ < std::chrono::seconds(3);
  const char* keys = saved ? TbrbTr(kSaved) : TbrbTr(kKeys);
  const float kw = small_font_->CalcTextSizeA(small_size_, FLT_MAX, 0.0f, keys).x;
  dl->AddText(small_font_, small_size_, ImVec2(p.x + width - kw - main_size_ * 0.3f, ky), U32(saved ? kGood : kTextDim), keys);
  if (note) dl->AddText(small_font_, small_size_, ImVec2(p.x + main_size_ * 0.3f, ky), U32(g_theme.accent), TbrbTr(kNote));
  ImGui::Dummy(ImVec2(width, height));
}

void Toggle() {
  if (g_menu) {
    g_menu->BeginClose();  // deleted once the buttons are up (OnClose clears g_menu)
    return;
  }
  g_menu = new DebugMenu(g_drawer);  // owns itself, as every ImGuiDialog
}

}  // namespace

void TbrbDebugMenuFonts(ImFontAtlas* atlas) {
  if (!atlas) return;
  // Latin with Latin Extended-A (the five languages and more), dashes, bullets, the ellipsis,
  // arrows and the triangles.
  static const ImWchar kRanges[] = {0x0020, 0x017F, 0x2010, 0x2027, 0x2190, 0x2193, 0x25B2, 0x25C0, 0};
  ImFontConfig config;
  config.OversampleH = 2;
  config.OversampleV = 1;
  bool done = false;
#ifdef __SWITCH__
  // The console's own font (the shared Standard font), as the GTA IV and Prototype ports' menus.
  if (R_SUCCEEDED(plInitialize(PlServiceType_User))) {
    PlFontData data{};
    if (R_SUCCEEDED(plGetSharedFontByType(&data, PlSharedFontType_Standard)) && data.address && data.size) {
      config.FontDataOwnedByAtlas = false;  // the system's shared memory
      for (int i = 0; i < 2; ++i) {
        g_font_main[i] = atlas->AddFontFromMemoryTTF(data.address, int(data.size), kMainSize[i], &config, kRanges);
        g_font_small[i] = atlas->AddFontFromMemoryTTF(data.address, int(data.size), kSmallSize[i], &config, kRanges);
      }
      done = g_font_main[0] != nullptr;
    }
  }
  REXLOG_INFO("debug menu: {}", done ? "the console's font" : "no console font: the pixel font");
#else
  // PC test build: a font of the machine's, else the SDK's copy of Dear ImGui's Roboto.
  const char* const kPaths[] = {
      "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
#ifdef TBRB_IMGUI_FONT_DIR
      TBRB_IMGUI_FONT_DIR "/Roboto-Medium.ttf",
#endif
  };
  for (const char* path : kPaths) {
    if (!std::filesystem::exists(path)) continue;
    for (int i = 0; i < 2; ++i) {
      g_font_main[i] = atlas->AddFontFromFileTTF(path, kMainSize[i], &config, kRanges);
      g_font_small[i] = atlas->AddFontFromFileTTF(path, kSmallSize[i], &config, kRanges);
    }
    done = g_font_main[0] != nullptr;
    REXLOG_INFO("debug menu: font {}", path);
    break;
  }
#endif
  if (!done) {
    for (int i = 0; i < 2; ++i) g_font_main[i] = g_font_small[i] = nullptr;
  }
}

// TbrbApp::OnCreateDialogs: the shortcut that opened the SDK's settings list opens this menu.
void TbrbDebugMenuInstall(rex::ui::ImGuiDrawer* drawer, const std::filesystem::path& config_path) {
  g_drawer = drawer;
  g_config_path = config_path;
  // The "next start" settings as the game started with them.
  for (auto& e : rex::cvar::GetRegistry()) {
    if (e.lifecycle == rex::cvar::Lifecycle::kRequiresRestart) g_values_at_start[e.name] = e.getter();
  }
  rex::ui::UnregisterBind("bind_settings");
  rex::ui::RegisterBind("bind_debug_menu", "F4", "Toggle Pepperland NX's debug menu", Toggle);
}
