// Downloadable content (1.1.0): the songs bought for The Beatles: Rock Band on the Xbox 360, read from
// the packages the console keeps, without extracting them.
//
// An Xbox 360 keeps each downloaded package as one file in
//   Content/0000000000000000/454108B1/00000002/<42-character name>
// (a "LIVE" STFS container). Copy that file, or the whole 454108B1 folder, into the port's dlc
// folder (switch/tbrb-nx/dlc/ on the SD card). At start every file there is checked: an Xbox 360
// package of downloadable content for this game is handed to the SDK's content manager
// (ContentManager::RegisterExternalPackage, this port's SDK patch), which lists it to the game with
// the console's common content and mounts it from the file itself when the game opens it. Nothing is
// extracted, written or deleted: the files stay as they were copied.
//
// The game finds its downloadable songs itself (it enumerates the content and reads each package's
// songs file), so the new songs appear in its song list as they did on the Xbox 360.
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <system_error>
#include <vector>

#include <fmt/format.h>

#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/filesystem/devices/stfs_container_device.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xam/content_manager.h>

REXCVAR_DEFINE_BOOL(tbrb_dlc, true, "TBRB/Gameplay",
                    "Downloadable content|Load the Xbox 360 downloadable content packages copied "
                    "to the dlc folder (switch/tbrb-nx/dlc/), so their songs are in the song list")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_STRING(tbrb_dlc_folder, "", "TBRB/Advanced",
                      "DLC folder|Where the downloadable content packages are. Empty: the dlc "
                      "folder next to tbrb.nro")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

namespace {
constexpr uint32_t kTbrbTitleId = 0x454108B1;
constexpr int kMaxDepth = 5;        // dlc/454108B1/00000002/<file> is depth 3
constexpr size_t kMaxFiles = 4096;  // a folder with more than this is not a DLC folder

struct DlcEntry {
  std::string name;     // the package's own (English) name
  std::string file;     // relative to the dlc folder
  uint64_t bytes = 0;
};

std::mutex g_mutex;
std::vector<DlcEntry> g_found;
std::vector<std::string> g_skipped;  // "file: why", for the debug menu and the log
std::filesystem::path g_folder;

std::filesystem::path DlcFolder() {
  const std::string configured = REXCVAR_GET(tbrb_dlc_folder);
  if (!configured.empty()) return std::filesystem::path(configured);
  return rex::filesystem::GetExecutableFolder() / "dlc";
}
}  // namespace

// Called once the runtime exists and before the game starts (TbrbApp::OnPostSetup).
void TbrbDlcRegister(rex::Runtime* runtime) {
  if (!REXCVAR_GET(tbrb_dlc)) {
    REXLOG_INFO("DLC: off (tbrb_dlc = false)");
    return;
  }
  auto* kernel = runtime ? runtime->kernel_state() : nullptr;
  auto* content = kernel ? kernel->content_manager() : nullptr;
  if (!content) {
    REXLOG_WARN("DLC: no content manager, downloadable content not loaded");
    return;
  }
  const std::filesystem::path folder = DlcFolder();
  std::error_code ec;
  if (!std::filesystem::is_directory(folder, ec)) {
    REXLOG_INFO("DLC: no dlc folder ({}): no downloadable content", folder.string());
    std::lock_guard<std::mutex> lock(g_mutex);
    g_folder = folder;
    return;
  }
  std::vector<std::filesystem::path> files;
  auto it = std::filesystem::recursive_directory_iterator(
      folder, std::filesystem::directory_options::skip_permission_denied, ec);
  for (; !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec)) {
    if (it.depth() >= kMaxDepth) {
      it.disable_recursion_pending();
      continue;
    }
    const std::string leaf = it->path().filename().string();
    if (!leaf.empty() && leaf[0] == '.') {  // ._ files and .DS_Store from a Mac, hidden folders
      if (it->is_directory(ec)) it.disable_recursion_pending();
      continue;
    }
    if (it->is_regular_file(ec)) files.push_back(it->path());
    if (files.size() > kMaxFiles) break;
  }
  std::sort(files.begin(), files.end());

  std::vector<DlcEntry> found;
  std::vector<std::string> skipped;
  for (const auto& file : files) {
    const std::string rel = std::filesystem::relative(file, folder, ec).generic_string();
    std::string why;
    // Peek at the title first: a package for another game is said as such.
    if (const auto header = rex::filesystem::StfsContainerDevice::ReadPackageHeader(file)) {
      const uint32_t title = header->metadata.execution_info.title_id;
      if (title != kTbrbTitleId) {
        skipped.push_back(rel + ": a package for another game (title " +
                          fmt::format("{:08X}", title) + ")");
        continue;
      }
    }
    if (!content->RegisterExternalPackage(file, &why)) {
      skipped.push_back(rel + ": " + why);
      continue;
    }
    DlcEntry e;
    e.file = rel;
    e.bytes = std::filesystem::file_size(file, ec);
    for (const auto& ext : content->external_packages()) {
      if (ext.path == file) e.name = ext.display_name;
    }
    found.push_back(std::move(e));
  }
  for (const auto& e : found) {
    REXLOG_INFO("DLC: {} ({}, {:.1f} MB)", e.name.empty() ? e.file : e.name, e.file,
                double(e.bytes) / (1024.0 * 1024.0));
  }
  for (const auto& s : skipped) REXLOG_INFO("DLC: skipped {}", s);
  REXLOG_INFO("DLC: {} package(s) from {}", found.size(), folder.string());
  std::lock_guard<std::mutex> lock(g_mutex);
  g_found = std::move(found);
  g_skipped = std::move(skipped);
  g_folder = folder;
}

// For the debug menu: the packages loaded ("name|file|MB") and the files skipped.
std::vector<std::string> TbrbDlcLines(std::vector<std::string>* skipped, std::string* folder) {
  std::lock_guard<std::mutex> lock(g_mutex);
  std::vector<std::string> out;
  for (const auto& e : g_found) {
    out.push_back(fmt::format("{}|{}|{:.1f}", e.name, e.file, double(e.bytes) / (1024.0 * 1024.0)));
  }
  if (skipped) *skipped = g_skipped;
  if (folder) *folder = g_folder.string();
  return out;
}
