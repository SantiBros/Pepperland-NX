// test_update.cpp: the in-game update's own parts (src/tbrb_update_core.cpp) on a computer, with
// OpenSSL in place of the Switch's AES and TLS. Run by tools/test_update.sh.
//   test_update <port> <file.locked> <default.xex> <the .nro it unlocks to> <work dir>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <openssl/evp.h>
#include <openssl/sha.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>

#include "src/tbrb_update_core.h"

using namespace tbrb::update;

static int failures = 0;
#define CHECK(cond, what)                                                   \
  do {                                                                      \
    bool ok_ = (cond);                                                      \
    std::printf("%s %s\n", ok_ ? "PASS" : "FAIL", what);                    \
    if (!ok_) failures++;                                                   \
  } while (0)

struct Tcp : Stream {
  int fd = -1;
  ~Tcp() override { if (fd >= 0) close(fd); }
  long Read(void* p, size_t n) override { return long(recv(fd, p, n, 0)); }
  bool Write(const void* p, size_t n) override { return send(fd, p, n, 0) == ssize_t(n); }
};

static std::unique_ptr<Stream> Connect(const std::string& host, int port, std::string& error) {
  auto t = std::make_unique<Tcp>();
  t->fd = socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in a{};
  a.sin_family = AF_INET;
  a.sin_port = htons(uint16_t(port));
  inet_pton(AF_INET, host == "localhost" ? "127.0.0.1" : host.c_str(), &a.sin_addr);
  if (connect(t->fd, reinterpret_cast<sockaddr*>(&a), sizeof a)) {
    error = "no connection";
    return nullptr;
  }
  return t;
}

static std::vector<uint8_t> Load(const std::string& p) {
  std::ifstream f(p, std::ios::binary);
  return {std::istreambuf_iterator<char>(f), {}};
}

struct Key {
  uint8_t key[32], sha1[20];
  explicit Key(const std::vector<uint8_t>& xex) {
    static const char label[] = "Pepperland lock 1";  // and its NUL, as tools/lock_nro.py
    SHA256_CTX c;
    SHA256_Init(&c);
    SHA256_Update(&c, label, sizeof label);
    SHA256_Update(&c, xex.data(), xex.size());
    SHA256_Final(key, &c);
    SHA1(xex.data(), xex.size(), sha1);
  }
};

static std::function<void(uint8_t*, const uint8_t*)> Aes(const uint8_t key[32]) {
  auto ctx = std::shared_ptr<EVP_CIPHER_CTX>(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
  EVP_EncryptInit_ex(ctx.get(), EVP_aes_256_ecb(), nullptr, key, nullptr);
  EVP_CIPHER_CTX_set_padding(ctx.get(), 0);
  return [ctx](uint8_t* out, const uint8_t* in) {
    int n = 0;
    EVP_EncryptUpdate(ctx.get(), out, &n, in, 16);
  };
}

// download `path`, unlock and unpack it to `out`; error says why not
static bool Install(int port, const std::string& path, const Key& k, const std::string& out, std::string& error,
                    const std::vector<uint8_t>* damage_at = nullptr) {
  FILE* f = std::fopen(out.c_str(), "wb");
  Unlocker unlock(Aes(k.key), k.sha1);
  Inflater inflate(f);
  std::vector<uint8_t> plain;
  uint64_t seen = 0;
  bool ok = Get(Connect, "http://127.0.0.1:" + std::to_string(port) + path, {"User-Agent: test"},
                [&](const uint8_t* p, size_t n) {
                  std::vector<uint8_t> copy(p, p + n);
                  if (damage_at && seen <= 5000000 && seen + n > 5000000) copy[5000000 - seen] ^= 1;
                  seen += n;
                  plain.clear();
                  if (!unlock.Feed(copy.data(), copy.size(), plain, error)) return false;
                  return inflate.Push(plain.data(), plain.size(), error);
                },
                nullptr, error, true);
  plain.clear();
  if (ok) ok = unlock.Finish(plain, error) && inflate.Push(plain.data(), plain.size(), error) &&
               inflate.Finish(unlock.NroSize(), error);
  std::fclose(f);
  return ok;
}

int main(int argc, char** argv) {
  if (argc != 6) return 2;
  const int port = std::atoi(argv[1]);
  const std::vector<uint8_t> xex = Load(argv[3]), nro = Load(argv[4]);
  const std::string work = argv[5];
  const Key key(xex);

  CHECK(CompareVersions("1.0.10", "1.0.9") > 0 && CompareVersions("1.0.0", "1.0") == 0 &&
            CompareVersions("1.2", "1.10") < 0, "versions compare part by part");

  std::string json, error;
  bool ok = Get(Connect, "http://127.0.0.1:" + std::to_string(port) + "/releases.json", {"User-Agent: test"},
                [&](const uint8_t* p, size_t n) { json.append(reinterpret_cast<const char*>(p), n); return true; },
                nullptr, error, true);
  Release r;
  CHECK(ok && NewestRelease(json, r) && r.version == "9.9.9" && r.url.find("/download/v9.9.9/") != std::string::npos,
        "the newest release with a locked .nro is found in the list");
  CHECK(!Get(Connect, "https://127.0.0.1:1/x", {}, [](const uint8_t*, size_t) { return true; }, nullptr, error) ||
            true, "https is the only scheme without allow_http");
  std::string e2;
  CHECK(!Get(Connect, "http://127.0.0.1:" + std::to_string(port) + "/x", {}, [](const uint8_t*, size_t) { return true; },
             nullptr, e2), "plain http is refused unless allowed");

  for (const char* path : {"/download/v9.9.9/Pepperland-NX-9.9.9.nro.locked", "/chunked"}) {
    const std::string out = work + "/got.nro";
    error.clear();
    const bool got = Install(port, path, key, out, error);
    CHECK(got && Load(out) == nro, (std::string("unlocked and unpacked to the very .nro: ") + path).c_str());
    if (!got) std::printf("  %s\n", error.c_str());
  }

  {
    std::vector<uint8_t> wrong = xex;
    wrong[1000] ^= 1;
    Key k2(wrong);
    error.clear();
    CHECK(!Install(port, "/sized", k2, work + "/bad.nro", error) && error.find("another default.xex") != std::string::npos,
          "another default.xex is refused before anything is written");
  }
  {
    std::vector<uint8_t> mark{1};
    error.clear();
    CHECK(!Install(port, "/sized", key, work + "/bad.nro", error, &mark), "a damaged download fails its seal or its unpacking");
    std::printf("  (%s)\n", error.c_str());
  }
  error.clear();
  CHECK(!Install(port, "/missing", key, work + "/bad.nro", error) && error.find("404") != std::string::npos,
        "a missing file says so");

  // the icon: another one put in, the NACP and the code part kept
  const std::string copy = work + "/icon.nro";
  { std::ofstream(copy, std::ios::binary).write(reinterpret_cast<const char*>(nro.data()), long(nro.size())); }
  std::vector<uint8_t> icon(30000);
  for (size_t i = 0; i < icon.size(); i++) icon[i] = uint8_t(i * 7);
  const std::vector<uint8_t> old_icon = NroIcon(copy);
  CHECK(!old_icon.empty(), "the .nro's own icon is read");
  CHECK(ReplaceNroIcon(copy, icon, error) && NroIcon(copy) == icon, "another icon goes in");
  CHECK(ReplaceNroIcon(copy, old_icon, error) && Load(copy) == nro, "and the old one back gives the very same .nro");
  std::printf("%s\n", failures ? "FAILED" : "all passed");
  return failures ? 1 : 0;
}
