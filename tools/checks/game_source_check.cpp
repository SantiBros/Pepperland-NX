// Host check of the SDK's game sources (rex/filesystem/game_source.h): finds the game in a folder,
// mounts it (extracted folder, disc image, split image or Games on Demand package) and compares
// every file with the extracted original, byte for byte, reading from several threads at once.
//   game_source_check SOURCE ORIGINAL_DIR [threads]
// Built against librexruntime.so with the port's flags (see tools/checks/README).
#include <atomic>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include <rex/filesystem/device.h>
#include <rex/filesystem/entry.h>
#include <rex/filesystem/file.h>
#include <rex/filesystem/game_source.h>
#include <rex/system/xtypes.h>

namespace fs = std::filesystem;

int main(int argc, char** argv) {
  if (argc < 3) return 2;
  const int threads = argc > 3 ? std::atoi(argv[3]) : 4;
  const auto source = rex::filesystem::FindGameSource(argv[1]);
  std::printf("source: %s\n", source.Describe().c_str());
  if (source.kind == rex::filesystem::GameSource::Kind::kNone) return 1;
  auto device = rex::filesystem::CreateGameDevice(source, "", true);
  if (!device) {
    std::printf("FAIL: could not mount\n");
    return 1;
  }
  std::vector<uint8_t> xex;
  std::printf("default.xex via ReadGameFile: %s (%zu bytes)\n",
              rex::filesystem::ReadGameFile(source, "default.xex", &xex) ? "ok" : "FAIL", xex.size());

  std::vector<fs::path> files;
  for (auto& e : fs::recursive_directory_iterator(argv[2])) {
    if (e.is_regular_file()) files.push_back(fs::relative(e.path(), argv[2]));
  }
  std::atomic<size_t> next{0}, bad{0}, bytes{0};
  auto worker = [&] {
    std::vector<uint8_t> a(1 << 20), b(1 << 20);
    for (size_t i; (i = next.fetch_add(1)) < files.size();) {
      std::string guest = files[i].string();
      for (auto& c : guest) if (c == '/') c = '\\';
      rex::filesystem::Entry* entry = device->ResolvePath(guest);
      if (!entry) {
        std::printf("FAIL: %s not in the image\n", guest.c_str());
        ++bad;
        continue;
      }
      std::ifstream in(fs::path(argv[2]) / files[i], std::ios::binary);
      rex::filesystem::File* file = nullptr;
      if (XFAILED(entry->Open(rex::filesystem::FileAccess::kGenericRead, &file))) {
        ++bad;
        continue;
      }
      size_t offset = 0;
      // Odd read sizes, so reads cross sectors, blocks and hash tables.
      size_t chunk = 65536 + 4096 * (i % 7) + 333 * (i % 5);
      for (;;) {
        in.read(reinterpret_cast<char*>(a.data()), std::streamsize(chunk));
        const size_t want = size_t(in.gcount());
        size_t got = 0;
        file->ReadSync(std::span<uint8_t>(b.data(), want ? want : 1), offset, &got);
        if (want == 0) break;
        if (got != want || std::memcmp(a.data(), b.data(), want) != 0) {
          std::printf("FAIL: %s differs at %zu (%zu of %zu bytes)\n", guest.c_str(), offset, got,
                      want);
          ++bad;
          break;
        }
        offset += want;
        bytes += want;
      }
      file->Destroy();
    }
  };
  std::vector<std::thread> pool;
  for (int t = 0; t < threads; ++t) pool.emplace_back(worker);
  for (auto& t : pool) t.join();
  std::printf("%zu files, %zu MB compared with %d threads: %zu different\n", files.size(),
              size_t(bytes >> 20), threads, size_t(bad));
  return bad ? 1 : 0;
}
