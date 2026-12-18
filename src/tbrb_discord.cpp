// Discord (1.1.0): what Switch Discord Activity shows while Pepperland NX runs.
//
// Switch Discord Activity (https://github.com/saekaze/switch-discord-activity) is a background
// module that puts the running game on the player's Discord status. It reads the game's name from
// the title that runs, so a homebrew shows as "Homebrew" (from the Homebrew Menu) or as the name of
// the forwarder or game it runs as. With its "homebrew presence" (docs/homebrew-presence.md in that
// project; a module version that has it is needed), a homebrew says what it is in
//   sdmc:/config/switchrpc_presence
// with its own process id: the module shows that name only while this very process runs, so a file
// left by a crash never labels anything else. The file is written here when the game starts, again
// when the second line changes (menus, a song, Theater Mode), and deleted when the game closes.
//
// Nothing is sent anywhere from here: the module does the posting, with the player's own login and
// settings (with its "Game name" off, Discord only says "Playing a game").
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <thread>

#include <fmt/format.h>

#include <rex/cvar.h>
#include "tbrb_cores.h"
#include <rex/logging.h>

#include "tbrb_ui_text.h"

#ifdef __SWITCH__
#include <sys/stat.h>
#include <switch.h>
#else
#include <unistd.h>
#endif

REXCVAR_DEFINE_BOOL(tbrb_discord, true, "TBRB/System",
                    "Discord status|With Switch Discord Activity installed: Discord shows The "
                    "Beatles: Rock Band, and whether you are in the menus, playing a song or "
                    "watching one in Theater Mode, instead of \"Homebrew\"");
REXCVAR_DEFINE_STRING(tbrb_discord_icon, "sunburst", "TBRB/System",
                      "Discord picture|The picture next to the game on Discord: one of the port's "
                      "two icons, or none")
    .allowed({"sunburst", "flower", "none"});

float TbrbEmulateFps();
bool TbrbInSong();
bool TbrbTheaterActive();

namespace {
constexpr const char* kName = "The Beatles: Rock Band";

std::thread g_thread;
std::mutex g_mutex;
std::condition_variable g_wake;
bool g_stop = false;
std::string g_written;  // what the file holds now ("" = no file)

std::string PresencePath() {
#ifdef __SWITCH__
  return "sdmc:/config/switchrpc_presence";
#else
  // PC test build: only where the test asks for it.
  const char* p = std::getenv("TBRB_DISCORD_FILE");
  return p ? p : "";
#endif
}

uint64_t OwnProcessId() {
#ifdef __SWITCH__
  u64 pid = 0;
  if (R_FAILED(svcGetProcessId(&pid, CUR_PROCESS_HANDLE))) return 0;
  return pid;
#else
  return uint64_t(getpid());
#endif
}

std::string IconUrl() {
  const std::string icon = REXCVAR_GET(tbrb_discord_icon);
  if (icon == "none") return {};
  // The port's own icons, published with the installer page (original artwork, no game art).
  return "https://santibros.github.io/Pepperland-NX/icons/" + std::string(icon == "flower" ? "flower" : "sunburst") +
         ".jpg";
}

std::string StateLine() {
  // In the game's language: Discord shows it to your friends as you see the game.
  static const TbrbText kTheater = {"Watching a song in Theater Mode", "Regarde une chanson en mode cinéma",
                                    "Sieht einen Song im Kinomodus", "Viendo una canción en el modo cine",
                                    "Guarda un brano in modalità cinema"};
  static const TbrbText kSong = {"Playing a song", "Joue une chanson", "Spielt einen Song",
                                 "Tocando una canción", "Suona un brano"};
  static const TbrbText kMenus = {"In the menus", "Dans les menus", "In den Menüs", "En los menús",
                                  "Nei menu"};
  if (TbrbTheaterActive()) return TbrbTr(kTheater);
  if (TbrbInSong()) return TbrbTr(kSong);
  return TbrbTr(kMenus);
}

void RemoveFile(const std::string& path) {
  if (!path.empty() && std::remove(path.c_str()) == 0) {
    REXLOG_INFO("discord: removed {}", path);
  }
}

void WriteIfChanged(const std::string& path, uint64_t pid) {
  if (path.empty()) return;
  if (!REXCVAR_GET(tbrb_discord)) {
    if (!g_written.empty()) RemoveFile(path);
    g_written.clear();
    return;
  }
  const std::string text = fmt::format(
      "# Switch Discord Activity: what this homebrew is (Pepperland NX; removed when it closes)\n"
      "version=1\npid={}\nname={}\nstate={}\n{}",
      pid, kName, StateLine(), IconUrl().empty() ? std::string() : "icon=" + IconUrl() + "\n");
  if (text == g_written) return;
#ifdef __SWITCH__
  ::mkdir("sdmc:/config", 0777);
#endif
  FILE* f = std::fopen(path.c_str(), "w");
  if (!f) {
    if (g_written.empty()) REXLOG_WARN("discord: could not write {}", path);
    return;
  }
  const bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
  const bool closed = std::fclose(f) == 0;
  if (ok && closed) {
    if (g_written.empty()) REXLOG_INFO("discord: {} for Switch Discord Activity (pid {})", path, pid);
    g_written = text;
  }
}

void Loop() {
  TbrbPreferCore3("Discord");
  const std::string path = PresencePath();
  const uint64_t pid = OwnProcessId();
  std::unique_lock<std::mutex> lock(g_mutex);
  while (!g_stop) {
    WriteIfChanged(path, pid);
    g_wake.wait_for(lock, std::chrono::seconds(2), [] { return g_stop; });
  }
  RemoveFile(path);
  g_written.clear();
}
}  // namespace

// For the debug menu: what the Discord status file says now.
std::string TbrbDiscordState() {
  static const TbrbText kOff = {"Off: no status file for Switch Discord Activity.",
                                "Non : pas de fichier d'état pour Switch Discord Activity.",
                                "Aus: keine Statusdatei für Switch Discord Activity.",
                                "No: sin archivo de estado para Switch Discord Activity.",
                                "No: nessun file di stato per Switch Discord Activity."};
  static const TbrbText kPc = {"PC test build: no status file (set TBRB_DISCORD_FILE to write one).",
                               "Version de test PC : pas de fichier d'état (TBRB_DISCORD_FILE pour en écrire un).",
                               "PC-Testversion: keine Statusdatei (TBRB_DISCORD_FILE setzen, um eine zu schreiben).",
                               "Versión de prueba de PC: sin archivo de estado (TBRB_DISCORD_FILE para escribir uno).",
                               "Versione di prova PC: nessun file di stato (TBRB_DISCORD_FILE per scriverne uno)."};
  static const TbrbText kNotYet = {"Not written yet (%s).", "Pas encore écrit (%s).", "Noch nicht geschrieben (%s).",
                                   "Aún sin escribir (%s).", "Non ancora scritto (%s)."};
  static const TbrbText kShows = {"Switch Discord Activity shows \"%s\" - %s (%s; needs a module version that reads it).",
                                  "Switch Discord Activity affiche « %s » - %s (%s ; il faut une version du module qui le lit).",
                                  "Switch Discord Activity zeigt „%s“ - %s (%s; braucht eine Modulversion, die sie liest).",
                                  "Switch Discord Activity muestra \"%s\" - %s (%s; necesita una versión del módulo que lo lea).",
                                  "Switch Discord Activity mostra \"%s\" - %s (%s; serve una versione del modulo che lo legga)."};
  if (!REXCVAR_GET(tbrb_discord)) return TbrbTr(kOff);
  const std::string path = PresencePath();
  if (path.empty()) return TbrbTr(kPc);
  char line[512];
  std::lock_guard<std::mutex> lock(g_mutex);
  if (g_written.empty()) {
    std::snprintf(line, sizeof(line), TbrbTr(kNotYet), path.c_str());
    return line;
  }
  std::snprintf(line, sizeof(line), TbrbTr(kShows), kName, StateLine().c_str(), path.c_str());
  return line;
}

void TbrbDiscordStart() {
  if (g_thread.joinable() || PresencePath().empty()) return;
  if (OwnProcessId() == 0) {
    REXLOG_WARN("discord: no process id, no Discord status");
    return;
  }
  {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_stop = false;
  }
  g_thread = std::thread(Loop);
}

void TbrbDiscordStop() {
  {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_stop = true;
  }
  g_wake.notify_all();
  if (g_thread.joinable()) g_thread.join();
}
