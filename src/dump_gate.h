// The default.xex check at start-up.
//
// Adapted from project8-sw (src/game/src/dump_gate.h, GPL-3.0; see NOTICE).
//
// The code in generated/ is the translation of one single default.xex. With another executable, or
// none, the runtime logs "Entrypoint XEX not found" and aborts in its own teardown, which looks like
// a bug of the port. The check runs in OnConfigurePaths, the last hook before the Runtime exists, so
// refusing there leaves nothing half-made to take down.
//
// There is no setting to turn it off: on the Switch the NRO comes ready-made, and the hash is the
// only guarantee that the player's files match the build.
//
// Cost: reading ~11 MB and one SHA-256, once, before the window opens. From a disc image or a Games
// on Demand package the same file is read through the same device the game will use.
//
// Classify/Explain depend only on the standard library and the table, so a test can compile the
// decision alone in a host test. Enforce, which reads the file and logs, needs the SDK.

#pragma once

#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>

#include "supported_dumps.h"

#if __has_include(<rex/crypto/sha256.h>)
#include <filesystem>
#include <vector>

#include <rex/crypto/sha256.h>
#include <rex/filesystem/game_source.h>
#include <rex/logging.h>
#include <unistd.h>
#define TBRB_DUMP_GATE_ENFORCE 1
#endif

namespace dump_gate {

enum class Verdict {
  kOk,          // the hash matches a row of the table
  kNoRoot,      // game_data_root is not a folder (or an image file)
  kNoXex,       // it exists, but there is no game in it (no default.xex, image or package)
  kUnreadable,  // it is there and could not be read
  kWrongBuild,  // a default.xex the size of a supported release, different hash
  kUnknown,     // neither
};

// The decision alone, from the SHA-256 (lowercase hex) and the size of default.xex.
inline Verdict Classify(std::string_view sha256, uint64_t size) {
  for (const auto& row : tbrb::identify::kSupportedDumps) {
    if (row.sha256 == sha256) return Verdict::kOk;
  }
  // The same size hints at "same game, another release"; it only changes the message.
  for (const auto& row : tbrb::identify::kSupportedDumps) {
    if (row.xex_size == size) return Verdict::kWrongBuild;
  }
  return Verdict::kUnknown;
}

inline const char* Explain(Verdict v) {
  switch (v) {
    case Verdict::kOk:
      return "";
    case Verdict::kNoRoot:
      return "No game data was found.\n"
             "This port ships no game content. It needs the files from your own The Beatles: Rock Band\n"
             "disc, in a folder named game next to the program.";
    case Verdict::kNoXex:
      return "That folder does not contain the game.\n"
             "Put one of these in it: the files extracted from your disc (default.xex and the rest),\n"
             "an ISO of the disc (whole, or split as game.iso.001, game.iso.002, ...), or the game\n"
             "converted to Games on Demand (the folder that iso2god makes).";
    case Verdict::kUnreadable:
      return "The game files could not be read.\n"
             "They may be incomplete, or this account may not have permission to read them.";
    case Verdict::kWrongBuild:
      return "Those game files are from a different release.\n"
             "This is the right game, but not the disc release this port was built from.";
    case Verdict::kUnknown:
      return "Those files are not the game this port plays.\n"
             "The folder contains a default.xex, but not the The Beatles: Rock Band this port was built for.";
  }
  return "";
}

#if TBRB_DUMP_GATE_ENFORCE

// default.xex comes from wherever the game is: the extracted folder, a disc image or a Games on
// Demand package (rex/filesystem/game_source.h), the same search the runtime mounts with.
inline Verdict Evaluate(const std::filesystem::path& game_data_root,
                        rex::filesystem::GameSource* found = nullptr) {
  std::error_code ec;
  if (game_data_root.empty() || (!std::filesystem::is_directory(game_data_root, ec) &&
                                 !std::filesystem::is_regular_file(game_data_root, ec))) {
    return Verdict::kNoRoot;
  }
  const auto source = rex::filesystem::FindGameSource(game_data_root);
  if (found) *found = source;
  if (source.kind == rex::filesystem::GameSource::Kind::kNone) return Verdict::kNoXex;
  std::vector<uint8_t> bytes;
  if (!rex::filesystem::ReadGameFile(source, "default.xex", &bytes) || bytes.empty()) {
    return source.kind == rex::filesystem::GameSource::Kind::kFolder ? Verdict::kUnreadable
                                                                      : Verdict::kNoXex;
  }
  const std::string_view view(reinterpret_cast<const char*>(bytes.data()), bytes.size());
  return Classify(rex::crypto::sha256(view), bytes.size());
}

// Refuses by the short way out: std::exit would run static destructors, and the teardown is exactly
// where the case without the check aborts.
inline void Enforce(const std::filesystem::path& game_data_root) {
  rex::filesystem::GameSource source;
  const Verdict v = Evaluate(game_data_root, &source);
  if (v == Verdict::kOk) {
    REXLOG_INFO("dump gate: default.xex accepted, from the {}", source.Describe());
    return;
  }
  const std::string where =
      game_data_root.empty() ? "(nowhere - no game data folder was given)" : game_data_root.string();
  REXLOG_ERROR("dump gate: refused ({}) in {} ({})", static_cast<int>(v), where,
               source.Describe());
  std::string found;
  for (const auto& r : source.rejected) found += "  " + r + "\n";
  if (!found.empty()) found = "Found, but not usable:\n" + found + "\n";
  std::fprintf(stderr,
               "\nThe Beatles: Rock Band cannot start.\n\n%s\n\n%sLooked in: %s\n\n"
               "This port contains no game content and will never download any. You supply\n"
               "the files from a disc you own; nothing else will do.\n\n",
               Explain(v), found.c_str(), where.c_str());
  std::fflush(stderr);
  std::fflush(stdout);
  ::_exit(3);
}

#endif  // TBRB_DUMP_GATE_ENFORCE

}  // namespace dump_gate
