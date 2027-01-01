// Downloadable content and custom songs: the songs bought for The Beatles: Rock Band on the Xbox 360
// (1.1.0), and custom songs made for this game (1.2.0), read from their packages without
// extracting them.
//
// An Xbox 360 keeps each downloaded package as one file in
//   Content/0000000000000000/454108B1/00000002/<42-character name>
// (a "LIVE" or "CON" STFS container). Two folders next to tbrb.nro hold them:
//   dlc/          the official downloadable content (title 454108B1)
//   CustomSongs/  custom songs made for The Beatles: Rock Band (the TBRB Custom DLC Project's,
//                 which carry the generic title FFFE07D1 that the customs tools write)
// Either folder takes the file itself or the whole 454108B1 folder. Nothing is extracted, written or
// deleted: the files stay as they were copied.
//
// At start every package is opened once, read-only, and its songs/songs.dta read: what songs it has,
// that their chart, audio and scene files are in it, and that they are The Beatles: Rock Band songs
// (game_origin beatles). A package that is damaged, made for another game (a Rock Band 3 custom
// song, for example), or that repeats a song already loaded is left out, with the reason in the
// log and in the debug menu: the game would list such a song and then never start it. The rest are
// handed to the SDK's content manager (ContentManager::RegisterExternalPackage, this port's SDK
// patch), which lists them to the game with the console's common content and mounts each one from
// its file when the game opens it. The game finds its songs itself, as on the Xbox 360.
//
// The check also records which package holds each song, so the chart reader for Smart Auto Strum
// (tbrb_song_chart.cpp) opens that one package, instead of searching all of them (1.1.0 did, on
// the game's thread, as the song started: with many packages the song stood still for seconds).
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <map>
#include <mutex>
#include <span>
#include <string>
#include <system_error>
#include <vector>

#include <fmt/format.h>

#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/filesystem/devices/stfs_container_device.h>
#include <rex/filesystem/entry.h>
#include <rex/filesystem/file.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/string.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xam/content_manager.h>

#include "hx_data.h"

REXCVAR_DEFINE_BOOL(tbrb_dlc, true, "TBRB/Gameplay",
                    "Downloadable content|Load the Xbox 360 downloadable content packages copied "
                    "to the dlc folder (switch/tbrb-nx/dlc/), so their songs are in the song list")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_STRING(tbrb_dlc_folder, "", "TBRB/Advanced",
                      "DLC folder|Where the downloadable content packages are. Empty: the dlc "
                      "folder next to tbrb.nro")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_BOOL(tbrb_custom_songs, true, "TBRB/Gameplay",
                    "Custom songs|Load the custom songs made for The Beatles: Rock Band copied to "
                    "the CustomSongs folder (switch/tbrb-nx/CustomSongs/)")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_STRING(tbrb_custom_songs_folder, "", "TBRB/Advanced",
                      "Custom songs folder|Where the custom song packages are. Empty: the "
                      "CustomSongs folder next to tbrb.nro")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

namespace {
constexpr uint32_t kTbrbTitleId = 0x454108B1;
constexpr uint32_t kGenericCustomTitle = 0xFFFE07D1;  // the customs tools' title, any game
constexpr uint32_t kRockBand3TitleId = 0x45410914;
constexpr int kMaxDepth = 5;        // dlc/454108B1/00000002/<file> is depth 3
constexpr size_t kMaxFiles = 4096;  // a folder with more than this is not a DLC folder
constexpr size_t kMaxSongsDta = 4 * 1024 * 1024;

struct DlcSong {
  std::string id;        // the song's short name (its top-level symbol in songs.dta)
  std::string name;      // its title
  int32_t song_id = 0;
  std::string base;      // songs/NAME/NAME, the files' path without extension
  std::string origin;    // game_origin
};

struct DlcEntry {
  std::string name;     // the package's own (English) name
  std::string file;     // relative to its folder
  std::filesystem::path path;
  bool custom = false;
  uint64_t bytes = 0;
  std::vector<DlcSong> songs;
};

struct SongPlace {
  std::filesystem::path package;
  std::string base;  // songs/NAME/NAME
};

std::mutex g_mutex;
std::vector<DlcEntry> g_found;
std::vector<std::string> g_skipped;  // "file: why", for the debug menu and the log
std::filesystem::path g_folder, g_custom_folder;
std::map<std::string, SongPlace> g_songs;  // short name (lower case) -> its package

std::string Lower(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return char(std::tolower(c)); });
  return s;
}

std::filesystem::path FolderFrom(const std::string& configured, const char* leaf) {
  if (!configured.empty()) return std::filesystem::path(configured);
  return rex::filesystem::GetExecutableFolder() / leaf;
}

// Files a computer leaves next to the ones copied: never packages, never worth a line in the log.
bool IsJunk(const std::string& leaf) {
  if (leaf.empty() || leaf[0] == '.') return true;  // ._ files and .DS_Store from a Mac, hidden ones
  const std::string l = Lower(leaf);
  return l == "thumbs.db" || l == "desktop.ini" || l == "readme.txt" || l == "put-dlc-here.txt" ||
         l == "put-custom-songs-here.txt";
}

std::vector<std::filesystem::path> ListPackages(const std::filesystem::path& folder) {
  std::vector<std::filesystem::path> files;
  std::error_code ec;
  if (!std::filesystem::is_directory(folder, ec)) return files;
  auto it = std::filesystem::recursive_directory_iterator(
      folder, std::filesystem::directory_options::skip_permission_denied, ec);
  for (; !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec)) {
    if (it.depth() >= kMaxDepth) {
      it.disable_recursion_pending();
      continue;
    }
    const std::string leaf = it->path().filename().string();
    if (IsJunk(leaf)) {
      if (it->is_directory(ec)) it.disable_recursion_pending();
      continue;
    }
    if (it->is_regular_file(ec)) files.push_back(it->path());
    if (files.size() > kMaxFiles) break;
  }
  std::sort(files.begin(), files.end());
  return files;
}

bool ReadEntry(rex::filesystem::Entry* entry, size_t limit, std::vector<uint8_t>* out) {
  if (!entry || entry->size() == 0 || entry->size() > limit) return false;
  rex::filesystem::File* file = nullptr;
  if (XFAILED(entry->Open(rex::filesystem::FileAccess::kGenericRead, &file)) || !file) return false;
  out->resize(entry->size());
  size_t done = 0;
  bool ok = true;
  while (done < out->size()) {
    size_t got = 0;
    if (XFAILED(file->ReadSync(std::span<uint8_t>(out->data() + done, out->size() - done), done,
                               &got)) ||
        got == 0) {
      ok = false;
      break;
    }
    done += got;
  }
  file->Destroy();
  return ok;
}

const hx::Node* Child(const hx::Node& list, std::string_view head) {
  for (const hx::Node& n : list.items) {
    if (n.Heads(head) && n.items.size() >= 2) return &n;
  }
  return nullptr;
}

std::string TextOf(const hx::Node& n) {
  if (n.type == hx::kInt) return std::to_string(n.i);
  return n.s;
}

// The songs of a songs.dta: each top-level (NAME (name "...") (song_id N) (song (name PATH)) ...).
bool ParseSongs(const std::vector<uint8_t>& bytes, std::vector<DlcSong>* songs, std::string* error) {
  const std::string_view text(reinterpret_cast<const char*>(bytes.data()), bytes.size());
  hx::Node root;
  if (!hx::ParseDta(text, &root, error)) return false;
  for (const hx::Node& top : root.items) {
    if (!hx::IsArrayType(top.type) || top.items.size() < 2) continue;
    const hx::Node& head = top.items[0];
    if (head.type != hx::kSymbol && head.type != hx::kString) continue;
    DlcSong s;
    s.id = head.s;
    if (const hx::Node* n = Child(top, "name")) s.name = TextOf(n->items[1]);
    if (const hx::Node* n = Child(top, "song_id")) {
      s.song_id = n->items[1].type == hx::kInt ? n->items[1].i : 0;
    }
    if (const hx::Node* n = Child(top, "game_origin")) s.origin = TextOf(n->items[1]);
    if (const hx::Node* song = Child(top, "song")) {
      if (const hx::Node* n = Child(*song, "name")) s.base = TextOf(n->items[1]);
    }
    if (s.base.empty()) continue;  // not a song (a pack's own entry, an upgrade): left to the game
    songs->push_back(std::move(s));
  }
  if (songs->empty()) {
    *error = "no songs in it";
    return false;
  }
  return true;
}

// songs/NAME/NAME -> its three files: NAME.mid, NAME.mogg and gen/NAME.milo_xbox.
std::string MissingFile(rex::filesystem::StfsContainerDevice& device, const std::string& base) {
  std::string win = base;
  std::replace(win.begin(), win.end(), '/', '\\');
  const size_t slash = win.rfind('\\');
  const std::string dir = slash == std::string::npos ? "" : win.substr(0, slash + 1);
  const std::string leaf = slash == std::string::npos ? win : win.substr(slash + 1);
  for (const std::string& f : {win + ".mid", win + ".mogg", dir + "gen\\" + leaf + ".milo_xbox"}) {
    if (!device.ResolvePath(f)) {
      std::string shown = f;
      std::replace(shown.begin(), shown.end(), '\\', '/');
      return shown;
    }
  }
  return "";
}

struct Checked {
  bool ok = false;
  std::string why;
  DlcEntry entry;
};

// Opens one package read-only and checks it as said at the top.
Checked CheckPackage(const std::filesystem::path& file, const std::string& rel, bool in_custom_folder) {
  Checked c;
  c.entry.file = rel;
  c.entry.path = file;
  std::error_code ec;
  c.entry.bytes = std::filesystem::file_size(file, ec);
  const auto header = rex::filesystem::StfsContainerDevice::ReadPackageHeader(file);
  if (!header) {
    c.why = "not an Xbox 360 content package (no LIVE, PIRS or CON header)";
    return c;
  }
  const uint32_t title = header->metadata.execution_info.title_id;
  if (title == kGenericCustomTitle) {
    c.entry.custom = true;
  } else if (title == kRockBand3TitleId) {
    c.why = "a Rock Band 3 package (title 45410914): The Beatles: Rock Band can't play Rock Band 3 "
            "songs";
    return c;
  } else if (title != kTbrbTitleId) {
    c.why = fmt::format("a package for another game (title {:08X})", title);
    return c;
  }
  if (header->metadata.content_type != rex::system::XContentType::kMarketplaceContent) {
    c.why = fmt::format("content type {:08X}, not downloadable content (00000002)",
                        uint32_t(header->metadata.content_type.get()));
    return c;
  }
  c.entry.name = rex::string::to_utf8(
      header->metadata.display_name(rex::system::XLanguage::kEnglish));
  rex::filesystem::StfsContainerDevice device("\\Device\\TbrbDlcCheck", file);
  if (!device.Initialize()) {
    c.why = "damaged or incomplete (it could not be read; copy it again)";
    return c;
  }
  std::vector<uint8_t> dta;
  if (!ReadEntry(device.ResolvePath("songs\\songs.dta"), kMaxSongsDta, &dta)) {
    c.why = "no songs/songs.dta in it: not a song package";
    return c;
  }
  std::string error;
  if (!ParseSongs(dta, &c.entry.songs, &error)) {
    if (c.entry.custom) {
      c.why = "its songs/songs.dta could not be read (" + error + ")";
      return c;
    }
    // Official content the port can't read is still the game's to read.
    REXLOG_WARN("DLC: {}: songs.dta not understood by the port ({}); loaded as it is", rel, error);
    c.entry.songs.clear();
  }
  for (const DlcSong& s : c.entry.songs) {
    if (c.entry.custom && Lower(s.origin) != "beatles") {
      c.why = fmt::format("\"{}\" is made for another game (game_origin {}), not The Beatles: "
                          "Rock Band",
                          s.name.empty() ? s.id : s.name, s.origin.empty() ? "missing" : s.origin);
      return c;
    }
    const std::string missing = MissingFile(device, s.base);
    if (!missing.empty()) {
      if (c.entry.custom) {
        c.why = fmt::format("\"{}\" has no {}", s.name.empty() ? s.id : s.name, missing);
        return c;
      }
      REXLOG_WARN("DLC: {}: \"{}\" has no {}", rel, s.name.empty() ? s.id : s.name, missing);
    }
  }
  if (in_custom_folder && !c.entry.custom) {
    REXLOG_INFO("DLC: {} is official downloadable content (it can also go in the dlc folder)", rel);
  } else if (!in_custom_folder && c.entry.custom) {
    REXLOG_INFO("DLC: {} is a custom song (it can also go in the CustomSongs folder)", rel);
  }
  if (c.entry.name.empty()) c.entry.name = rel;
  c.ok = true;
  return c;
}
}  // namespace

// Called once the runtime exists and before the game starts (TbrbApp::OnPostSetup).
void TbrbDlcRegister(rex::Runtime* runtime) {
  const bool dlc_on = REXCVAR_GET(tbrb_dlc), custom_on = REXCVAR_GET(tbrb_custom_songs);
  const std::filesystem::path folder = FolderFrom(REXCVAR_GET(tbrb_dlc_folder), "dlc");
  const std::filesystem::path custom_folder =
      FolderFrom(REXCVAR_GET(tbrb_custom_songs_folder), "CustomSongs");
  {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_folder = folder;
    g_custom_folder = custom_folder;
  }
  if (!dlc_on && !custom_on) {
    REXLOG_INFO("DLC: off (tbrb_dlc = false, tbrb_custom_songs = false)");
    return;
  }
  auto* kernel = runtime ? runtime->kernel_state() : nullptr;
  auto* content = kernel ? kernel->content_manager() : nullptr;
  if (!content) {
    REXLOG_WARN("DLC: no content manager, downloadable content not loaded");
    return;
  }
  const auto start = std::chrono::steady_clock::now();
  std::vector<DlcEntry> found;
  std::vector<std::string> skipped;
  std::map<std::string, SongPlace> songs;
  std::map<std::string, std::string> by_short, by_id;  // song -> the file that brought it
  // The official content first: when a custom song repeats one, the official one is kept.
  struct Source {
    std::filesystem::path folder;
    bool on, custom_folder;
    const char* label;
  };
  const Source sources[] = {{folder, dlc_on, false, "dlc"},
                            {custom_folder, custom_on, true, "CustomSongs"}};
  for (const Source& src : sources) {
    if (!src.on) {
      REXLOG_INFO("DLC: the {} folder is off", src.label);
      continue;
    }
    std::error_code ec;
    if (!std::filesystem::is_directory(src.folder, ec)) {
      REXLOG_INFO("DLC: no {} folder ({})", src.label, src.folder.string());
      continue;
    }
    for (const auto& file : ListPackages(src.folder)) {
      const std::string rel = std::string(src.label) + "/" +
                              std::filesystem::relative(file, src.folder, ec).generic_string();
      Checked c = CheckPackage(file, rel, src.custom_folder);
      if (!c.ok) {
        skipped.push_back(rel + ": " + c.why);
        continue;
      }
      // A song already loaded from another package: the game would see two songs with one name
      // (or one number) and could start the wrong one, or none.
      std::string clash;
      for (const DlcSong& s : c.entry.songs) {
        const std::string key = Lower(s.id);
        if (auto it = by_short.find(key); it != by_short.end()) {
          clash = fmt::format("its song \"{}\" ({}) is already in {}", s.name, s.id, it->second);
          break;
        }
        if (s.song_id) {
          if (auto it = by_id.find(std::to_string(s.song_id)); it != by_id.end()) {
            clash = fmt::format("its song \"{}\" has number {}, already used by {}", s.name,
                                s.song_id, it->second);
            break;
          }
        }
      }
      if (!clash.empty()) {
        skipped.push_back(rel + ": " + clash);
        continue;
      }
      std::string why;
      if (!content->RegisterExternalPackage(file, &why, c.entry.custom ? kTbrbTitleId : 0)) {
        skipped.push_back(rel + ": " + why);
        continue;
      }
      for (const DlcSong& s : c.entry.songs) {
        by_short[Lower(s.id)] = rel;
        if (s.song_id) by_id[std::to_string(s.song_id)] = rel;
        songs[Lower(s.id)] = SongPlace{file, s.base};
      }
      found.push_back(std::move(c.entry));
    }
  }
  size_t official = 0, custom = 0, song_count = 0;
  for (const auto& e : found) {
    (e.custom ? custom : official)++;
    song_count += e.songs.size();
    std::string names;
    for (const auto& s : e.songs) names += (names.empty() ? "" : ", ") + (s.name.empty() ? s.id : s.name);
    REXLOG_INFO("DLC: {}{} ({}, {:.1f} MB): {}", e.name, e.custom ? " [custom]" : "", e.file,
                double(e.bytes) / (1024.0 * 1024.0), names.empty() ? "songs read by the game" : names);
  }
  for (const auto& s : skipped) REXLOG_INFO("DLC: skipped {}", s);
  REXLOG_INFO("DLC: {} official and {} custom package(s), {} song(s), {} skipped, checked in {} ms",
              official, custom, song_count, skipped.size(),
              std::chrono::duration_cast<std::chrono::milliseconds>(
                  std::chrono::steady_clock::now() - start).count());
  std::lock_guard<std::mutex> lock(g_mutex);
  g_found = std::move(found);
  g_skipped = std::move(skipped);
  g_songs = std::move(songs);
}

// Which package holds a downloadable song, and its files' path in it (songs/NAME/NAME): for the
// chart reader. False for a song on the disc, or one the port could not read.
bool TbrbDlcFindSong(const std::string& song, std::filesystem::path* package, std::string* base) {
  std::lock_guard<std::mutex> lock(g_mutex);
  auto it = g_songs.find(Lower(song));
  if (it == g_songs.end()) return false;
  *package = it->second.package;
  *base = it->second.base;
  return true;
}

// For the debug menu: the packages loaded ("name|file|MB") and the files skipped.
std::vector<std::string> TbrbDlcLines(std::vector<std::string>* skipped, std::string* folder) {
  std::lock_guard<std::mutex> lock(g_mutex);
  std::vector<std::string> out;
  for (const auto& e : g_found) {
    out.push_back(fmt::format("{}{}|{}|{:.1f}", e.name, e.custom ? " [custom]" : "", e.file,
                              double(e.bytes) / (1024.0 * 1024.0)));
  }
  if (skipped) *skipped = g_skipped;
  if (folder) {
    *folder = g_folder.string();
    if (!g_custom_folder.empty()) *folder += "  ·  " + g_custom_folder.string();
  }
  return out;
}
