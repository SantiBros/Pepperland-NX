// Host check for the Settings menu's script changes (src/tbrb_menu_patch.cpp, src/hx_data.cpp).
//
//   menu_patch_check GAME_GEN_DIR OUT_DIR [IMAGE_DUMP]
//
// IMAGE_DUMP: the game's executable image as loaded at 0x82000000 (a dump from a PC run), to find
// the checksum table entries of the changed files.
// 1. Every .dtb in the archive decodes and encodes back to the same bytes.
// 2. The patch builds, the new header parses, and each changed file read back through the new
//    header (original archives + appended bytes) decrypts to the patched script.
// 3. Writes the changed scripts, decrypted, to OUT_DIR for reading. OUT_DIR holds game data: it is
//    for a local check only.
// 4. With IMAGE_DUMP, finds the changed files' entries in the game's checksum table.
// 5. Scene files: every .milo_xbox unpacks and packs back to the same bytes; a changed one reads
//    back, unpacks, and differs from the original only inside the changed picture. Its unpacked
//    bytes go to OUT_DIR too (name.unpacked). The button prompts' pictures are made as with the
//    default controls.
//
// Build: c++ -std=c++20 -O1 -o menu_patch_check tools/checks/menu_patch_check.cpp src/hx_data.cpp \
//          src/tbrb_menu_patch.cpp -lz
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../../src/hx_data.h"
#include "../../src/tbrb_menu_patch.h"

static std::vector<uint8_t> ReadAll(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

static bool ReadAt(const std::string& path, uint64_t offset, uint32_t size, std::vector<uint8_t>* out) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return false;
  f.seekg(std::streamoff(offset));
  out->resize(size);
  f.read(reinterpret_cast<char*>(out->data()), size);
  return uint32_t(f.gcount()) == size;
}

int main(int argc, char** argv) {
  if (argc < 3) {
    std::fprintf(stderr, "usage: %s GAME_GEN_DIR OUT_DIR\n", argv[0]);
    return 2;
  }
  const std::string gen = argv[1], out_dir = argv[2];
  const std::string root = gen.substr(0, gen.rfind('/'));  // game folder
  const std::vector<uint8_t> header = ReadAll(gen + "/main_xbox.hdr");
  hx::ArkHeader hdr;
  std::string e;
  if (!hdr.Parse(header, &e)) {
    std::printf("FAIL header: %s\n", e.c_str());
    return 1;
  }
  std::printf("header: version %u, %zu archives, %zu entries\n", hdr.version, hdr.sizes.size(),
              hdr.entries.size());
  auto read = [&](const std::string& archive, uint64_t offset, uint32_t size, std::vector<uint8_t>* out) {
    return ReadAt(root + "/" + archive, offset, size, out);
  };
  auto read_entry = [&](const hx::ArkHeader& h, const hx::ArkEntry& en, const std::vector<uint8_t>* tail,
                        uint64_t tail_start, std::vector<uint8_t>* out) {
    size_t index = 0;
    while (index + 1 < h.sizes.size() && en.offset >= h.ArchiveStart(index + 1)) ++index;
    const uint64_t local = en.offset - h.ArchiveStart(index);
    if (tail && index + 1 == h.sizes.size() && local >= tail_start) {
      out->assign(tail->begin() + (local - tail_start), tail->begin() + (local - tail_start) + en.size);
      return true;
    }
    return read(h.paths[index], local, en.size, out);
  };

  // 1. Round trip.
  int dtbs = 0, bad = 0;
  for (const hx::ArkEntry& en : hdr.entries) {
    if (en.path.size() < 4 || en.path.compare(en.path.size() - 4, 4, ".dtb") != 0) continue;
    std::vector<uint8_t> raw;
    if (!read_entry(hdr, en, nullptr, 0, &raw)) { ++bad; continue; }
    bool enc = true;
    std::vector<uint8_t> plain = hx::Decrypt(raw.data(), raw.size());
    hx::Node n;
    e.clear();
    if (!hx::ParseDtb(plain, &n, &e)) {
      enc = false;
      plain = raw;
    }
    if (!hx::ParseDtb(plain, &n, &e) || hx::WriteDtb(n) != plain ||
        (enc && hx::Encrypt(plain, hx::CryptKey(raw.data(), raw.size())) != raw)) {
      std::printf("round trip FAIL %s (%s)\n", en.path.c_str(), e.c_str());
      ++bad;
    }
    ++dtbs;
  }
  std::printf("round trip: %d .dtb files, %d failed\n", dtbs, bad);
  int milos = 0, milo_bad = 0;
  for (const hx::ArkEntry& en : hdr.entries) {
    if (en.path.size() < 10 || en.path.compare(en.path.size() - 10, 10, ".milo_xbox") != 0) continue;
    std::vector<uint8_t> raw, back;
    hx::Milo m;
    if (!read_entry(hdr, en, nullptr, 0, &raw)) { ++milo_bad; continue; }
    if (raw.size() < 4 || raw[0] != 0xAF || raw[3] != 0xCB) continue;  // other kinds of scene file
    e.clear();
    if (!m.Parse(raw, &e) || !m.Repack(&back, &e) || back != raw) {
      std::printf("scene round trip FAIL %s (%s)\n", en.path.c_str(), e.c_str());
      ++milo_bad;
    }
    ++milos;
  }
  std::printf("round trip: %d packed scene files, %d failed\n", milos, milo_bad);
  bad += milo_bad;

  // 2. The patch.
  tbrb::menu::Result r;
  tbrb::menu::Options options;
  // The button prompts as with the default controls (tbrb_settings_menu.cpp, SwitchPromptGlyphs).
  options.button_glyphs = {"A@green",  "B@red",       "X@blue",       "Y@yellow",  "A@green",
                           "B@red",    "ZR@blue",     "R@yellow",     "A@green",   "B@red",
                           "X@blue",   "Y@yellow",    "R@cream",      "Plus@cream", "B@orange",
                           "Minus@cream", "RStick@cream", "", "", ""};
  if (!tbrb::menu::Build(header, read, options, &r, &e)) {
    std::printf("FAIL build: %s\n", e.c_str());
    return 1;
  }
  std::printf("patch: %zu files, %zu bytes appended to %s (was %llu bytes), header %zu bytes\n",
              r.files.size(), r.appended.size(), r.last_archive.c_str(),
              (unsigned long long)r.last_archive_size, r.header.size());
  hx::ArkHeader nh;
  if (!nh.Parse(r.header, &e)) {
    std::printf("FAIL new header: %s\n", e.c_str());
    return 1;
  }
  int changed = 0;
  for (size_t k = 0; k < hdr.entries.size(); ++k) {
    const auto &a = hdr.entries[k], &b = nh.entries[k];
    if (a.path != b.path) { std::printf("FAIL entry order\n"); return 1; }
    if (a.offset != b.offset || a.size != b.size) ++changed;
  }
  for (size_t k = 0; k + 1 < hdr.sizes.size(); ++k) {
    if (hdr.sizes[k] != nh.sizes[k]) { std::printf("FAIL size of archive %zu changed\n", k); return 1; }
  }
  std::printf("entries changed: %d; last archive %u -> %u\n", changed, hdr.sizes.back(), nh.sizes.back());
  for (const auto& [path, plain] : r.plain) {
    const hx::ArkEntry* en = nh.Find(path);
    std::vector<uint8_t> raw;
    if (!en || !read_entry(nh, *en, &r.appended, r.last_archive_size, &raw)) {
      std::printf("FAIL read back %s\n", path.c_str());
      return 1;
    }
    if (path.size() > 10 && path.compare(path.size() - 10, 10, ".milo_xbox") == 0) {
      hx::Milo now, was;
      std::vector<uint8_t> orig;
      if (raw != plain || !now.Parse(raw, &e) || !read_entry(hdr, *hdr.Find(path), nullptr, 0, &orig) ||
          !was.Parse(orig, &e) || now.data.size() != was.data.size() || now.unpacked != was.unpacked) {
        std::printf("FAIL scene file %s: %s\n", path.c_str(), e.c_str());
        return 1;
      }
      size_t first = 0, last_diff = 0, diffs = 0;
      for (size_t i = 0; i < now.data.size(); ++i) {
        if (now.data[i] != was.data[i]) {
          if (!diffs++) first = i;
          last_diff = i;
        }
      }
      std::string name = path;
      for (char& c : name) if (c == '/') c = '_';
      std::ofstream(out_dir + "/" + name + ".unpacked", std::ios::binary)
          .write(reinterpret_cast<const char*>(now.data.data()), now.data.size());
      std::printf("ok %s (%zu bytes; %zu unpacked bytes changed, from %zu to %zu)\n", path.c_str(),
                  raw.size(), diffs, first, last_diff);
      continue;
    }
    std::vector<uint8_t> dec = hx::Decrypt(raw.data(), raw.size());
    hx::Node n;
    if (!hx::ParseDtb(dec, &n, &e)) dec = raw;
    if (dec != plain || !hx::ParseDtb(dec, &n, &e)) {
      std::printf("FAIL read back %s differs\n", path.c_str());
      return 1;
    }
    std::string name = path;
    for (char& c : name) if (c == '/') c = '_';
    std::ofstream(out_dir + "/" + name, std::ios::binary).write(reinterpret_cast<const char*>(dec.data()), dec.size());
    std::printf("ok %s (%zu bytes)\n", path.c_str(), raw.size());
  }
  if (argc > 3) {
    const std::vector<uint8_t> image = ReadAll(argv[3]);
    std::vector<tbrb::menu::ChecksumWrite> writes;
    if (!tbrb::menu::FindChecksums(image.data(), image.size(), 0x82000000, r, &writes, &e)) {
      std::printf("FAIL checksums: %s\n", e.c_str());
      return 1;
    }
    for (const auto& w : writes) std::printf("checksum entry at %08X\n", w.address);
  }
  std::printf(bad ? "FAILED\n" : "PASS\n");
  return bad ? 1 : 0;
}
