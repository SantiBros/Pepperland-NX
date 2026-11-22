// The in-game update's own parts (see tbrb_update_core.h).

#include "tbrb_update_core.h"

#include <unistd.h>
#include <zlib.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>

namespace tbrb::update {

namespace {

// a stream read ahead: lines for the headers and chunk sizes, the rest as it comes
class Reader {
 public:
  explicit Reader(Stream& s) : s_(s) {}
  long Some(uint8_t* out, size_t n) {  // up to n bytes: 0 at the end
    if (pos_ == buf_.size() && !Fill()) return eof_ ? 0 : -1;
    size_t k = std::min(n, buf_.size() - pos_);
    std::memcpy(out, buf_.data() + pos_, k);
    pos_ += k;
    return long(k);
  }
  bool Line(std::string& line) {
    for (;;) {
      size_t nl = buf_.find("\r\n", pos_);
      if (nl != std::string::npos) {
        line = buf_.substr(pos_, nl - pos_);
        pos_ = nl + 2;
        return true;
      }
      if (buf_.size() - pos_ > 8192 || !Fill()) return false;
    }
  }

 private:
  bool Fill() {
    if (pos_) {
      buf_.erase(0, pos_);
      pos_ = 0;
    }
    char b[16384];
    long n = s_.Read(b, sizeof b);
    if (n <= 0) {
      eof_ = n == 0;
      return false;
    }
    buf_.append(b, size_t(n));
    return true;
  }
  Stream& s_;
  std::string buf_;
  size_t pos_ = 0;
  bool eof_ = false;
};

std::string Lower(std::string s) {
  for (char& c : s) c = char(std::tolower(uint8_t(c)));
  return s;
}

uint64_t Be64(const uint8_t* p) {
  uint64_t v = 0;
  for (int i = 0; i < 8; i++) v = v << 8 | p[i];
  return v;
}
void PutBe64(uint8_t* p, uint64_t v) {
  for (int i = 7; i >= 0; i--, v >>= 8) p[i] = uint8_t(v);
}
uint32_t Le32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | uint32_t(p[3]) << 24; }
uint64_t Le64(const uint8_t* p) { return Le32(p) | uint64_t(Le32(p + 4)) << 32; }
void PutLe64(uint8_t* p, uint64_t v) {
  for (int i = 0; i < 8; i++, v >>= 8) p[i] = uint8_t(v);
}

}  // namespace

bool Get(const Connector& connect, const std::string& url, const std::vector<std::string>& headers,
         const std::function<bool(const uint8_t*, size_t)>& sink,
         const std::function<void(uint64_t, int64_t)>& progress, std::string& error,
         bool allow_http) {
  std::string at = url;
  for (int hop = 0; hop < 6; hop++) {
    std::string scheme = "https://";
    int port = 443;
    if (allow_http && at.compare(0, 7, "http://") == 0) {
      scheme = "http://";
      port = 80;
    } else if (at.compare(0, scheme.size(), scheme)) {
      error = "not an https address: " + at;
      return false;
    }
    size_t slash = at.find('/', scheme.size());
    std::string host =
        at.substr(scheme.size(), slash == std::string::npos ? std::string::npos : slash - scheme.size());
    std::string path = slash == std::string::npos ? "/" : at.substr(slash);
    std::string host_only = host;
    if (size_t colon = host.find(':'); colon != std::string::npos) {
      host_only = host.substr(0, colon);
      port = std::atoi(host.c_str() + colon + 1);
    }
    std::unique_ptr<Stream> s = connect(host_only, port, error);
    if (!s) return false;
    std::string req = "GET " + path + " HTTP/1.1\r\nHost: " + host + "\r\n";
    for (const std::string& h : headers) req += h + "\r\n";
    req += "Connection: close\r\n\r\n";
    if (!s->Write(req.data(), req.size())) {
      error = "could not send the request to " + host_only;
      return false;
    }
    Reader r(*s);
    std::string line;
    if (!r.Line(line) || line.compare(0, 5, "HTTP/")) {
      error = host_only + " gave no answer";
      return false;
    }
    size_t sp = line.find(' ');
    int status = sp == std::string::npos ? 0 : std::atoi(line.c_str() + sp + 1);
    std::string location;
    int64_t length = -1;
    bool chunked = false;
    for (;;) {
      if (!r.Line(line)) {
        error = host_only + "'s answer was cut off";
        return false;
      }
      if (line.empty()) break;
      size_t colon = line.find(':');
      if (colon == std::string::npos) continue;
      std::string name = Lower(line.substr(0, colon)), value = line.substr(colon + 1);
      value.erase(0, value.find_first_not_of(" \t"));
      if (name == "location") location = value;
      else if (name == "content-length") length = std::strtoll(value.c_str(), nullptr, 10);
      else if (name == "transfer-encoding") chunked = Lower(value).find("chunked") != std::string::npos;
    }
    if (status == 301 || status == 302 || status == 303 || status == 307 || status == 308) {
      if (location.empty()) {
        error = host_only + " redirected nowhere";
        return false;
      }
      at = location[0] == '/' ? scheme + host + location : location;
      continue;
    }
    if (status != 200) {
      error = host_only + " answered " + std::to_string(status);
      return false;
    }
    uint64_t got = 0;
    uint8_t b[16384];
    auto take = [&](uint64_t want) {  // want bytes of the body, or to the end when ~0
      while (want) {
        long n = r.Some(b, size_t(std::min<uint64_t>(want, sizeof b)));
        if (n == 0 && want == ~0ull) return true;
        if (n <= 0) {
          error = "the download from " + host_only + " broke off";
          return false;
        }
        if (!sink(b, size_t(n))) {
          if (error.empty()) error = "the download was stopped";
          return false;
        }
        got += uint64_t(n);
        if (want != ~0ull) want -= uint64_t(n);
        if (progress) progress(got, length);
      }
      return true;
    };
    if (!chunked) return take(length >= 0 ? uint64_t(length) : ~0ull);
    for (;;) {
      if (!r.Line(line)) {
        error = "the download from " + host_only + " broke off";
        return false;
      }
      uint64_t size = std::strtoull(line.c_str(), nullptr, 16);
      if (!size) return true;  // the trailer isn't needed: the connection closes
      if (!take(size) || !r.Line(line)) return false;
    }
  }
  error = "too many redirects";
  return false;
}

int CompareVersions(const std::string& a, const std::string& b) {
  size_t i = 0, j = 0;
  while (i < a.size() || j < b.size()) {
    long x = 0, y = 0;
    while (i < a.size() && std::isdigit(uint8_t(a[i]))) x = x * 10 + (a[i++] - '0');
    while (j < b.size() && std::isdigit(uint8_t(b[j]))) y = y * 10 + (b[j++] - '0');
    if (x != y) return x < y ? -1 : 1;
    while (i < a.size() && !std::isdigit(uint8_t(a[i]))) i++;
    while (j < b.size() && !std::isdigit(uint8_t(b[j]))) j++;
  }
  return 0;
}

bool NewestRelease(const std::string& json, Release& out) {
  const std::string key = "\"browser_download_url\"", prefix = "Pepperland-NX-", suffix = ".nro.locked";
  bool found = false;
  for (size_t at = json.find(key); at != std::string::npos; at = json.find(key, at + key.size())) {
    size_t q0 = json.find('"', json.find(':', at + key.size()));
    size_t q1 = q0 == std::string::npos ? q0 : json.find('"', q0 + 1);
    if (q1 == std::string::npos) break;
    std::string url = json.substr(q0 + 1, q1 - q0 - 1);
    size_t name = url.rfind('/');
    if (name == std::string::npos || url.size() < suffix.size() ||
        url.compare(url.size() - suffix.size(), suffix.size(), suffix))
      continue;
    name++;
    if (url.compare(name, prefix.size(), prefix)) continue;
    std::string version = url.substr(name + prefix.size(), url.size() - suffix.size() - name - prefix.size());
    if (version.empty() || !std::isdigit(uint8_t(version[0]))) continue;
    if (found && CompareVersions(version, out.version) <= 0) continue;
    out.version = version;
    out.url = url;
    out.size = 0;
    // the asset's "size", before its link in the same object
    size_t obj = json.rfind("\"name\"", at), sz = json.rfind("\"size\"", at);
    if (sz != std::string::npos && (obj == std::string::npos || sz > obj))
      out.size = std::strtoull(json.c_str() + json.find(':', sz) + 1, nullptr, 10);
    found = true;
  }
  return found;
}

Unlocker::Unlocker(std::function<void(uint8_t*, const uint8_t*)> encrypt, const uint8_t sha1[20])
    : encrypt_(std::move(encrypt)) {
  std::memcpy(sha1_, sha1, 20);
}

void Unlocker::Begin() {
  // H, and its multiples by 0..15 (as in mbed TLS's GCM)
  uint8_t zero[16] = {}, h[16];
  encrypt_(h, zero);
  uint64_t vh = Be64(h), vl = Be64(h + 8);
  hl_[8] = vl;
  hh_[8] = vh;
  for (int i = 4; i > 0; i >>= 1) {
    uint64_t t = (vl & 1) ? 0xE1000000ull << 32 : 0;
    vl = (vh << 63) | (vl >> 1);
    vh = (vh >> 1) ^ t;
    hl_[i] = vl;
    hh_[i] = vh;
  }
  for (int i = 2; i <= 8; i *= 2)
    for (int j = 1; j < i; j++) {
      hh_[i + j] = hh_[i] ^ hh_[j];
      hl_[i + j] = hl_[i] ^ hl_[j];
    }
  // J0 is the nonce and 1; the first block is encrypted with J0 + 1
  std::memcpy(j0_, header_.data() + 8, 12);
  j0_[15] = 1;
  std::memcpy(ctr_, j0_, 16);
  for (size_t i = 0; i < 64; i += 16) Ghash(header_.data() + i, 16);
  begun_ = true;
}

void Unlocker::Mult(uint8_t x[16]) const {
  static const uint64_t kLast4[16] = {0x0000, 0x1c20, 0x3840, 0x2460, 0x7080, 0x6ca0, 0x48c0, 0x54e0,
                                      0xe100, 0xfd20, 0xd940, 0xc560, 0x9180, 0x8da0, 0xa9c0, 0xb5e0};
  uint8_t lo = x[15] & 0xF;
  uint64_t zh = hh_[lo], zl = hl_[lo];
  for (int i = 15; i >= 0; i--) {
    lo = x[i] & 0xF;
    uint8_t hi = x[i] >> 4, rem;
    if (i != 15) {
      rem = zl & 0xF;
      zl = (zh << 60) | (zl >> 4);
      zh = (zh >> 4) ^ (kLast4[rem] << 48);
      zh ^= hh_[lo];
      zl ^= hl_[lo];
    }
    rem = zl & 0xF;
    zl = (zh << 60) | (zl >> 4);
    zh = (zh >> 4) ^ (kLast4[rem] << 48);
    zh ^= hh_[hi];
    zl ^= hl_[hi];
  }
  PutBe64(x, zh);
  PutBe64(x + 8, zl);
}

void Unlocker::Ghash(const uint8_t* block, size_t n) {
  for (size_t i = 0; i < n; i++) x_[i] ^= block[i];
  Mult(x_);
}

void Unlocker::Crypt(const uint8_t* c, size_t n, std::vector<uint8_t>& out) {
  Ghash(c, n);
  for (int i = 15; i >= 12 && !++ctr_[i]; i--) {
  }
  uint8_t ks[16];
  encrypt_(ks, ctr_);
  size_t at = out.size();
  out.resize(at + n);
  for (size_t i = 0; i < n; i++) out[at + i] = c[i] ^ ks[i];
  done_ += n;
}

bool Unlocker::Feed(const uint8_t* p, size_t n, std::vector<uint8_t>& out, std::string& error) {
  if (!begun_) {
    size_t k = std::min(n, 64 - header_.size());
    header_.insert(header_.end(), p, p + k);
    p += k;
    n -= k;
    if (header_.size() < 64) return true;
    if (std::memcmp(header_.data(), "PEPLAND1", 8)) {
      error = "the download is not a locked Pepperland NX .nro";
      return false;
    }
    if (std::memcmp(header_.data() + 32, sha1_, 20)) {
      error = "this release needs another default.xex than your game's";
      return false;
    }
    flags_ = Le32(header_.data() + 20);
    size_ = Le64(header_.data() + 24);
    Begin();
  }
  pending_.insert(pending_.end(), p, p + n);
  // all but the last 16 bytes, which may be the tag
  if (pending_.size() > 16) {
    size_t whole = (pending_.size() - 16) / 16 * 16;
    out.reserve(out.size() + whole);
    for (size_t i = 0; i < whole; i += 16) Crypt(pending_.data() + i, 16, out);
    pending_.erase(pending_.begin(), pending_.begin() + long(whole));
  }
  return true;
}

bool Unlocker::Finish(std::vector<uint8_t>& out, std::string& error) {
  if (!begun_ || pending_.size() < 16) {
    error = "the download is cut short";
    return false;
  }
  size_t tail = pending_.size() - 16;
  if (tail) Crypt(pending_.data(), tail, out);
  uint8_t lengths[16];
  PutBe64(lengths, 64 * 8);
  PutBe64(lengths + 8, done_ * 8);
  Ghash(lengths, 16);
  uint8_t tag[16];
  encrypt_(tag, j0_);
  uint8_t diff = 0;
  for (int i = 0; i < 16; i++) diff |= uint8_t(tag[i] ^ x_[i] ^ pending_[tail + size_t(i)]);
  if (diff) {
    error = "the download doesn't match its seal: it was damaged on the way";
    return false;
  }
  return true;
}

struct Inflater::State {
  z_stream z{};
  FILE* out = nullptr;
  bool ok = false, ended = false;
  uint64_t total = 0;
};

Inflater::Inflater(FILE* out) : s_(std::make_unique<State>()) {
  s_->out = out;
  s_->ok = inflateInit2(&s_->z, -15) == Z_OK;
}

Inflater::~Inflater() {
  if (s_->ok) inflateEnd(&s_->z);
}

bool Inflater::Push(const uint8_t* p, size_t n, std::string& error) {
  if (!s_->ok) {
    error = "zlib could not start";
    return false;
  }
  z_stream& z = s_->z;
  z.next_in = const_cast<Bytef*>(p);
  z.avail_in = uInt(n);
  uint8_t buf[65536];
  while (z.avail_in && !s_->ended) {
    z.next_out = buf;
    z.avail_out = sizeof buf;
    const int rc = inflate(&z, Z_NO_FLUSH);
    if (rc != Z_OK && rc != Z_STREAM_END && rc != Z_BUF_ERROR) {
      error = "the .nro could not be unpacked";
      return false;
    }
    const size_t made = sizeof buf - z.avail_out;
    if (made && std::fwrite(buf, 1, made, s_->out) != made) {
      error = "the SD card could not take the new .nro (is it full?)";
      return false;
    }
    s_->total += made;
    if (rc == Z_STREAM_END) s_->ended = true;
    if (rc == Z_BUF_ERROR && !made) break;
  }
  // inflate can keep output back while input is all taken: drain it
  while (!s_->ended) {
    z.next_out = buf;
    z.avail_out = sizeof buf;
    const int rc = inflate(&z, Z_NO_FLUSH);
    const size_t made = sizeof buf - z.avail_out;
    if (made && std::fwrite(buf, 1, made, s_->out) != made) {
      error = "the SD card could not take the new .nro (is it full?)";
      return false;
    }
    s_->total += made;
    if (rc == Z_STREAM_END) s_->ended = true;
    if (!made || (rc != Z_OK && rc != Z_STREAM_END)) break;
  }
  return true;
}

bool Inflater::Finish(uint64_t size, std::string& error) {
  if (!s_->ended) {
    error = "the .nro's packed data ends early";
    return false;
  }
  if (s_->total != size) {
    error = "the unlocked .nro has the wrong size";
    return false;
  }
  return true;
}

namespace {

// The asset section: the .nro's size at 0x18 is where it starts; "ASET", then icon, NACP and RomFS
// as (offset from the section, size).
struct Assets {
  uint64_t start = 0;
  uint64_t off[3] = {}, size[3] = {};
};

bool ReadAssets(FILE* f, Assets& a) {
  uint8_t head[0x20];
  if (std::fseek(f, 0, SEEK_SET) || std::fread(head, 1, sizeof head, f) != sizeof head) return false;
  if (std::memcmp(head + 0x10, "NRO0", 4)) return false;
  a.start = Le32(head + 0x18);
  uint8_t aset[0x38];
  if (std::fseek(f, long(a.start), SEEK_SET) || std::fread(aset, 1, sizeof aset, f) != sizeof aset)
    return false;
  if (std::memcmp(aset, "ASET", 4)) return false;
  for (int k = 0; k < 3; k++) {
    a.off[k] = Le64(aset + 8 + k * 16);
    a.size[k] = Le64(aset + 16 + k * 16);
  }
  return true;
}

std::vector<uint8_t> ReadPart(FILE* f, const Assets& a, int k) {
  std::vector<uint8_t> v(size_t(a.size[k]));
  if (!v.empty() && (std::fseek(f, long(a.start + a.off[k]), SEEK_SET) ||
                     std::fread(v.data(), 1, v.size(), f) != v.size()))
    v.clear();
  return v;
}

}  // namespace

std::vector<uint8_t> NroIcon(const std::string& path) {
  std::vector<uint8_t> icon;
  if (FILE* f = std::fopen(path.c_str(), "rb")) {
    Assets a;
    if (ReadAssets(f, a)) icon = ReadPart(f, a, 0);
    std::fclose(f);
  }
  return icon;
}

bool ReplaceNroIcon(const std::string& path, const std::vector<uint8_t>& icon, std::string& error) {
  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) {
    error = "could not read " + path;
    return false;
  }
  Assets a;
  std::vector<uint8_t> nacp, romfs;
  bool ok = ReadAssets(f, a);
  if (ok) {
    nacp = ReadPart(f, a, 1);
    romfs = ReadPart(f, a, 2);
    ok = nacp.size() == a.size[1] && romfs.size() == a.size[2];
  }
  std::fclose(f);
  if (!ok) {
    error = "the new .nro has no asset section";
    return false;
  }
  // the code part stays; the asset section is written again after it, icon first
  std::vector<uint8_t> tail(0x38);
  std::memcpy(tail.data(), "ASET", 4);
  uint64_t at = 0x38;
  const std::vector<uint8_t>* parts[3] = {&icon, &nacp, &romfs};
  for (int k = 0; k < 3; k++) {
    PutLe64(tail.data() + 8 + k * 16, parts[k]->empty() ? 0 : at);
    PutLe64(tail.data() + 16 + k * 16, parts[k]->size());
    tail.insert(tail.end(), parts[k]->begin(), parts[k]->end());
    at += parts[k]->size();
  }
  f = std::fopen(path.c_str(), "r+b");
  if (!f) {
    error = "could not write " + path;
    return false;
  }
  ok = std::fseek(f, long(a.start), SEEK_SET) == 0 &&
       std::fwrite(tail.data(), 1, tail.size(), f) == tail.size();
  // the old section was longer if the old icon was: cut the file after the new one
  const long end = long(a.start + tail.size());
  ok = std::fflush(f) == 0 && ok;
  ok = ftruncate(fileno(f), end) == 0 && ok;
  ok = std::fclose(f) == 0 && ok;
  if (!ok) error = "the SD card could not take the icon";
  return ok;
}

}  // namespace tbrb::update
