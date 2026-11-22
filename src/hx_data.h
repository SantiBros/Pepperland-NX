// The game's script data (Harmonix "DataArray"): the encrypted .dtb files in its archive, the
// archive's header (main_xbox.hdr), and a reader for the small script snippets the port adds.
//
// The game's menus are scripts. The port changes a few of them as they are read (the main menu
// list, the main menu's script and the five language files) to add the Settings menu
// (tbrb_settings_menu.cpp). Nothing here contains game data: only the formats, and the port's own
// script text.
//
// Formats, as found in this game's files:
// - Encryption (.dtb and .hdr): the first 4 bytes are a key, little-endian; each following byte is
//   XORed with the low byte of the next value of a Park-Miller generator seeded with that key.
// - .dtb (after decryption): a byte 0x01, then the root array. An array is u16 count, u32 line,
//   then its nodes. A node is u32 type, then: u32 int, f32 float, u32 length + bytes for text types,
//   or an array for array types. All little-endian.
// - main_xbox.hdr (after decryption, version 5): u32 version, u32 archive count, u32 count + u32
//   sizes, u32 count + (u32 length + bytes) paths, u32 length + string table, u32 count + u32
//   string offsets, u32 count + entries of u64 offset, u32 name index, u32 folder index, u32 size,
//   u32 unpacked size (0 = stored). Offsets run across the archive files in order.
// - Scene files (.milo_xbox, magic CB BE DE AF read little-endian as 0xCBBEDEAF): u32 magic, u32
//   header size (where the first block starts), u32 block count, u32 largest unpacked block, then
//   u32 stored size per block and zeros up to the header size; each block is raw deflate data.
#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace hx {

enum Type : uint32_t {
  kInt = 0x00,
  kFloat = 0x01,
  kVar = 0x02,
  kFunc = 0x03,
  kObject = 0x04,
  kSymbol = 0x05,
  kEmpty = 0x06,
  kIfdef = 0x07,
  kElse = 0x08,
  kEndif = 0x09,
  kArray = 0x10,
  kCommand = 0x11,
  kString = 0x12,
  kProperty = 0x13,
  kDefine = 0x20,
  kInclude = 0x21,
  kMerge = 0x22,
  kIfndef = 0x23,
  kAutorun = 0x24,
  kUndef = 0x25,
};

bool IsArrayType(uint32_t type);
bool IsTextType(uint32_t type);

struct Node {
  uint32_t type = kInt;
  int32_t i = 0;              // kInt, and the raw value of the other non-text, non-array types
  float f = 0.0f;             // kFloat
  std::string s;              // text types
  uint32_t line = 0;          // array types
  std::vector<Node> items;    // array types

  static Node Int(int32_t v);
  static Node Sym(std::string_view v);
  static Node Arr(uint32_t type, std::vector<Node> items = {});

  bool IsSym(std::string_view v) const { return type == kSymbol && s == v; }
  // The first item, if this is an array that starts with the symbol `head`.
  bool Heads(std::string_view head) const {
    return IsArrayType(type) && !items.empty() && items[0].IsSym(head);
  }
};

// --- encryption --------------------------------------------------------------------------------
uint32_t CryptKey(const uint8_t* data, size_t size);
std::vector<uint8_t> Decrypt(const uint8_t* data, size_t size);  // drops the key
std::vector<uint8_t> Encrypt(const std::vector<uint8_t>& plain, uint32_t key);

// SHA-1, for the game's table of file checksums (see tbrb_menu_patch.h).
std::array<uint8_t, 20> Sha1(const uint8_t* data, size_t size);

// --- .dtb --------------------------------------------------------------------------------------
// `root` gets type kArray. Both accept and return decrypted bytes.
bool ParseDtb(const std::vector<uint8_t>& plain, Node* root, std::string* error);
std::vector<uint8_t> WriteDtb(const Node& root);

// The port's own snippets, in the game's text syntax: ( ) arrays, { } commands, [ ] properties,
// "strings" (\q is a quote, \n a new line), $variables, numbers, symbols ('quoted' or bare),
// kDataEmpty, and ; comments. No macros or #ifdef. Line numbers start at `first_line`.
bool ParseDta(std::string_view text, Node* root, std::string* error, uint32_t first_line = 1);

std::string ToText(const Node& node);  // for logs and checks

// --- main_xbox.hdr -----------------------------------------------------------------------------
struct ArkEntry {
  std::string path;     // "folder/name"
  uint64_t offset = 0;  // across all archive files
  uint32_t size = 0;
  uint32_t unpacked = 0;
  size_t at = 0;        // where the entry's offset starts in the decrypted header
};

struct ArkHeader {
  uint32_t key = 0;
  std::vector<uint8_t> plain;  // decrypted
  uint32_t version = 0;
  std::vector<uint32_t> sizes;
  std::vector<size_t> sizes_at;
  std::vector<std::string> paths;  // archive files, e.g. "gen/main_xbox_0.ark"
  std::vector<ArkEntry> entries;

  bool Parse(const std::vector<uint8_t>& encrypted, std::string* error);
  const ArkEntry* Find(std::string_view path) const;
  // Points an entry at new bytes (same header length) and keeps `plain` in step.
  void SetEntry(const ArkEntry& entry, uint64_t offset, uint32_t size);
  void SetArchiveSize(size_t index, uint32_t size);
  uint64_t ArchiveStart(size_t index) const;
  std::vector<uint8_t> Encrypted() const;
};

// A scene file's blocks, unpacked. Repack() writes the file again with the blocks whose bytes
// changed in `data` packed again and the others as they were stored, so the block sizes after
// unpacking (and so the largest one in the header) stay the same.
struct Milo {
  std::vector<uint8_t> header;                 // magic, sizes, padding
  std::vector<std::vector<uint8_t>> stored;    // each block as stored
  std::vector<size_t> unpacked;                // each block's size after unpacking
  std::vector<uint8_t> data;                   // all blocks, unpacked
  bool Parse(const std::vector<uint8_t>& file, std::string* error);
  bool Repack(std::vector<uint8_t>* out, std::string* error) const;
};

}  // namespace hx
