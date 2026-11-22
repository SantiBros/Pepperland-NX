// The player's name as the game can show it: a Switch profile nickname (UTF-8, up to 32 bytes)
// turned into an Xbox gamertag (ASCII letters, digits and spaces, at most 15 characters).
//
// The game draws the name with its own fonts, made for an ASCII gamertag. Accented Latin letters
// lose the accent ("Martín" -> "Martin", "Ñandú" -> "Nandu"); other scripts have no ASCII form and
// are dropped. A name with nothing left becomes "Player".
//
// Pure standard C++: tools/checks/player_name_check.cpp compiles it on the host.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace tbrb::player_name {

inline constexpr size_t kMaxLength = 15;  // XUSER_NAME_SIZE (16) minus the terminator

// The ASCII form of one Latin-1 / Latin Extended-A letter, or nullptr if it has none.
inline const char* Ascii(uint32_t c) {
  if (c >= 0xC0 && c <= 0xC5) return "A";
  if (c >= 0xE0 && c <= 0xE5) return "a";
  if (c >= 0xC8 && c <= 0xCB) return "E";
  if (c >= 0xE8 && c <= 0xEB) return "e";
  if (c >= 0xCC && c <= 0xCF) return "I";
  if (c >= 0xEC && c <= 0xEF) return "i";
  if ((c >= 0xD2 && c <= 0xD6) || c == 0xD8) return "O";
  if ((c >= 0xF2 && c <= 0xF6) || c == 0xF8) return "o";
  if (c >= 0xD9 && c <= 0xDC) return "U";
  if (c >= 0xF9 && c <= 0xFC) return "u";
  switch (c) {
    case 0xC6: return "AE";
    case 0xE6: return "ae";
    case 0xC7: return "C";
    case 0xE7: return "c";
    case 0xD0: return "D";
    case 0xF0: return "d";
    case 0xD1: return "N";
    case 0xF1: return "n";
    case 0xDD: return "Y";
    case 0xFD: case 0xFF: return "y";
    case 0xDE: return "Th";
    case 0xFE: return "th";
    case 0xDF: return "ss";
    case 0x152: return "OE";
    case 0x153: return "oe";
    case 0x160: return "S";
    case 0x161: return "s";
    case 0x17D: return "Z";
    case 0x17E: return "z";
    case 0x178: return "Y";
  }
  return nullptr;
}

inline std::string ToGamertag(std::string_view utf8) {
  std::string out;
  size_t i = 0;
  while (i < utf8.size() && out.size() < kMaxLength) {
    const uint8_t b = uint8_t(utf8[i]);
    uint32_t c = 0;
    size_t len = 1;
    if (b < 0x80) {
      c = b;
    } else if ((b & 0xE0) == 0xC0) {
      c = b & 0x1F;
      len = 2;
    } else if ((b & 0xF0) == 0xE0) {
      c = b & 0x0F;
      len = 3;
    } else if ((b & 0xF8) == 0xF0) {
      c = b & 0x07;
      len = 4;
    } else {
      ++i;  // a stray continuation byte
      continue;
    }
    if (i + len > utf8.size()) break;
    bool valid = true;
    for (size_t k = 1; k < len; ++k) {
      const uint8_t cb = uint8_t(utf8[i + k]);
      if ((cb & 0xC0) != 0x80) valid = false;
      c = (c << 6) | (cb & 0x3F);
    }
    i += valid ? len : 1;
    if (!valid) continue;
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
      out.push_back(char(c));
    } else if (c == ' ' || c == 0xA0 || c == '_' || c == '-' || c == '.') {
      // Gamertags have spaces; the rest becomes one so "Santi_2" reads "Santi 2". No space first
      // and no two in a row.
      if (!out.empty() && out.back() != ' ') out.push_back(' ');
    } else if (const char* a = Ascii(c)) {
      for (const char* p = a; *p && out.size() < kMaxLength; ++p) out.push_back(*p);
    }
  }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  return out.empty() ? std::string("Player") : out;
}

}  // namespace tbrb::player_name
