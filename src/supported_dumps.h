// The one default.xex this build was recompiled from. Only its SHA-256, size and title id:
// nothing from the game's content. An unknown hash is refused (src/dump_gate.h), no override.
#pragma once

#include <cstdint>
#include <string_view>

namespace tbrb::identify {

struct SupportedDump {
  std::string_view sha256;    // of default.xex, lowercase hex
  std::string_view title_id;  // from the XEX2 header
  std::string_view release;   // shown to the player
  uint64_t xex_size;          // bytes; only changes the message ("another release")
};

inline constexpr SupportedDump kSupportedDumps[] = {
    {"a47cbafbc7fc81e4e6cc9bd3ce317db5eaa9e57fe46aa5ebe09e153c37ca898b", "0x454108B1",
     "The Beatles: Rock Band (World) (En,Fr,De,Es,It), XEX 0.0.0.1", 11350016},
};

}  // namespace tbrb::identify
