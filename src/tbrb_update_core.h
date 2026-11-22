// The in-game update's own parts that don't depend on the Switch (src/tbrb_update.cpp): HTTP over a
// byte stream, the newest release's locked .nro in GitHub's list of releases, unlocking and
// unpacking that .nro as it downloads, and keeping the icon the player chose. Built into the port,
// and on a computer for its tests (tools/test_update.sh).
//
// Adapted from the in-app update of Spider-Man 2 (Xbox) for Nintendo Switch
// (SantiBros/SpiderMan2-2004-NX, switch/update_core.cpp, MIT) for this port's locked .nro
// (tools/lock_nro.py: "PEPLAND1", the .nro compressed with raw deflate inside AES-256-GCM).
#pragma once

#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace tbrb::update {

// A connection to a host's port: TLS through the Switch's own ssl service on the console, plain TCP
// to a local test server on a computer.
struct Stream {
  virtual ~Stream() = default;
  virtual long Read(void* p, size_t n) = 0;  // bytes read, 0 at the end, below 0 an error
  virtual bool Write(const void* p, size_t n) = 0;
};
using Connector =
    std::function<std::unique_ptr<Stream>(const std::string& host, int port, std::string& error)>;

// GET an https:// address (http:// too when allow_http, for the tests), following up to 5
// redirects. The body goes to sink as it comes (false from sink stops it); progress gets the bytes
// so far and the whole size (-1 when the server doesn't say).
bool Get(const Connector& connect, const std::string& url, const std::vector<std::string>& headers,
         const std::function<bool(const uint8_t*, size_t)>& sink,
         const std::function<void(uint64_t, int64_t)>& progress, std::string& error,
         bool allow_http = false);

// "1.0.10" against "1.0.9", part by part: below 0, 0 or above 0.
int CompareVersions(const std::string& a, const std::string& b);

// A release that has a locked .nro (Pepperland-NX-<version>.nro.locked).
struct Release {
  std::string version;
  std::string url;  // the file's download link on the release: a download GitHub counts
  uint64_t size = 0;
};
// The newest such release in the JSON of GitHub's list of releases (GET /repos/<owner>/<repo>/releases).
bool NewestRelease(const std::string& json, Release& out);

// A locked .nro (tools/lock_nro.py) unlocked as its bytes come: a 64 byte header ("PEPLAND1", the
// 12 byte nonce, the flags, the .nro's size, the SHA-1 of the default.xex it needs, 12 zero bytes)
// that is GCM's authenticated data, then the encrypted (and, with flag 1, raw-deflated) .nro and
// its 16 byte tag. Nothing it gives out is to be used before Finish says the tag is right.
class Unlocker {
 public:
  // encrypt: AES-256 of one 16 byte block under the key, the SHA-256 of "Pepperland lock 1\0" and
  // the game's default.xex; sha1: that default.xex's SHA-1, which the header must name.
  Unlocker(std::function<void(uint8_t* out, const uint8_t* in)> encrypt, const uint8_t sha1[20]);
  // The locked file's next bytes: the decrypted bytes that are known come out appended to out.
  bool Feed(const uint8_t* p, size_t n, std::vector<uint8_t>& out, std::string& error);
  // The file's end: its last bytes to out, and the tag checked.
  bool Finish(std::vector<uint8_t>& out, std::string& error);
  uint64_t NroSize() const { return size_; }
  bool Deflated() const { return flags_ & 1; }

 private:
  void Begin();
  void Crypt(const uint8_t* c, size_t n, std::vector<uint8_t>& out);  // n up to 16
  void Ghash(const uint8_t* block, size_t n);                          // n up to 16, zero padded
  void Mult(uint8_t x[16]) const;                                      // x times H in GF(2^128)

  std::function<void(uint8_t*, const uint8_t*)> encrypt_;
  uint8_t sha1_[20];
  std::vector<uint8_t> header_, pending_;
  bool begun_ = false;
  uint32_t flags_ = 0;
  uint64_t size_ = 0, done_ = 0;  // the .nro's size from the header, the encrypted bytes taken in
  uint8_t j0_[16] = {}, ctr_[16] = {}, x_[16] = {};
  uint64_t hh_[16] = {}, hl_[16] = {};  // H's multiples, 4 bits at a time
};

// Raw deflate (zlib's inflate with no header) into a file, as the bytes come.
class Inflater {
 public:
  explicit Inflater(FILE* out);
  ~Inflater();
  bool Push(const uint8_t* p, size_t n, std::string& error);
  // the stream must have ended, with exactly `size` bytes out
  bool Finish(uint64_t size, std::string& error);

 private:
  struct State;
  std::unique_ptr<State> s_;
};

// The icon (a JPEG) in an .nro's asset section; empty if it has none.
std::vector<uint8_t> NroIcon(const std::string& path);
// Puts `icon` in the .nro at `path` in place of its own, keeping its NACP and RomFS.
bool ReplaceNroIcon(const std::string& path, const std::vector<uint8_t>& icon, std::string& error);

}  // namespace tbrb::update
