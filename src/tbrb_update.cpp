// Updates from inside the game (see tbrb_update.h).

#include "tbrb_update.h"

#include <pthread.h>

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include <rex/cvar.h>
#include "tbrb_cores.h"
#include <rex/filesystem.h>
#include <rex/filesystem/game_source.h>
#include <rex/logging.h>

#include "tbrb_update_core.h"

#ifdef __SWITCH__
#include <netdb.h>
#include <switch.h>
#include <sys/socket.h>
#include <unistd.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <openssl/evp.h>
#include <openssl/sha.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#ifndef TBRB_VERSION_STRING
#define TBRB_VERSION_STRING "0.0.0"
#endif

REXCVAR_DEFINE_BOOL(tbrb_update_check, true, "TBRB/Gameplay",
                    "Look for a newer version on GitHub when the game starts (SETTINGS > SYSTEM > "
                    "Automatic Updates); nothing is downloaded without asking");

namespace {

using namespace tbrb::update;

constexpr const char* kReleases =
    "https://api.github.com/repos/SantiBros/Pepperland-NX/releases?per_page=30";
constexpr const char* kUserAgent =
    "User-Agent: Pepperland-NX/" TBRB_VERSION_STRING " (Nintendo Switch homebrew)";

enum State {
  kOff = 0, kIdle, kChecking, kUpToDate, kAvailable, kDownloading, kInstalled,
  kFailOffline, kFailGitHub, kFailDownload, kFailWrite, kFailGame,
};

std::mutex g_lock;
State g_state = kOff;
Release g_found;
std::atomic<int> g_percent{0};
std::atomic<bool> g_notify{false};
std::filesystem::path g_game_root;
std::string g_nro;  // this .nro
std::function<void()> g_quit;

// The checks, downloads and installs run on one worker thread, made when first needed and kept for
// the whole run. It is never detached: libnx has no pthread_detach (it answers ENOSYS, and
// std::thread::detach throws), which ended 1.0.0's first build at the start, on a black screen.
// It is made with pthread_create, which answers with a code instead of throwing, and joined at the
// end (TbrbUpdateStop).
std::mutex g_jobs;
std::condition_variable g_jobs_cv;
void (*g_job)() = nullptr;  // the job asked for from the menu
bool g_busy = false;        // a job runs
bool g_stop = false;
bool g_auto_check = false;  // the check at start is still to come, at g_auto_at
std::chrono::steady_clock::time_point g_auto_at;
pthread_t g_worker;
bool g_worker_made = false, g_worker_failed = false;
std::atomic<bool> g_stopping{false};  // read by a download, which then stops

void Set(State s) {
  std::lock_guard<std::mutex> lock(g_lock);
  g_state = s;
}

State Current() {
  std::lock_guard<std::mutex> lock(g_lock);
  return g_state;
}

int Part(const std::string& v, int i) {
  int part = 0, at = 0;
  for (size_t k = 0; k <= v.size(); ++k) {
    if (k == v.size() || v[k] == '.') {
      if (at++ == i) return part;
      part = 0;
    } else if (v[k] >= '0' && v[k] <= '9') {
      part = part * 10 + (v[k] - '0');
    }
  }
  return 0;
}

// --- the platform: network, TLS, AES-256 and SHA ------------------------------------------------

#ifdef __SWITCH__

// a TLS connection through the Switch's own ssl service: its trusted certificates and host check
class Tls : public Stream {
 public:
  ~Tls() override {
    if (conn_ok_) {
      if (ssl_fd_ >= 0) close(ssl_fd_);
      sslConnectionClose(&conn_);
    }
    if (ctx_ok_) sslContextClose(&ctx_);
    if (fd_ >= 0) close(fd_);
  }
  bool Open(const std::string& host, int port, std::string& error) {
    addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &res) || !res) {
      error = "could not find " + host;
      return false;
    }
    fd_ = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    const bool connected = fd_ >= 0 && connect(fd_, res->ai_addr, res->ai_addrlen) == 0;
    freeaddrinfo(res);
    if (!connected) {
      error = "could not connect to " + host;
      return false;
    }
    Result rc = sslCreateContext(&ctx_, SslVersion_Auto);
    ctx_ok_ = R_SUCCEEDED(rc);
    if (ctx_ok_) {
      rc = sslContextCreateConnection(&ctx_, &conn_);
      conn_ok_ = R_SUCCEEDED(rc);
    }
    if (!conn_ok_) {
      error = "the Switch's TLS could not start";
      return false;
    }
    ssl_fd_ = socketSslConnectionSetSocketDescriptor(&conn_, fd_);
    if (ssl_fd_ < 0 && errno != ENOENT) {
      error = "the Switch's TLS could not take the connection";
      return false;
    }
    rc = sslConnectionSetHostName(&conn_, host.c_str(), uint32_t(host.size()));
    if (R_SUCCEEDED(rc)) rc = sslConnectionDoHandshake(&conn_, nullptr, nullptr, nullptr, 0);
    if (R_FAILED(rc)) {
      error = "no secure connection to " + host + " (" + std::to_string(R_MODULE(rc)) + "-" +
              std::to_string(R_DESCRIPTION(rc)) + "; is the console's date right?)";
      return false;
    }
    return true;
  }
  long Read(void* p, size_t n) override {
    u32 got = 0;
    Result rc = sslConnectionRead(&conn_, p, uint32_t(std::min<size_t>(n, 0x10000)), &got);
    if (R_FAILED(rc)) return got ? long(got) : -1;
    return long(got);
  }
  bool Write(const void* p, size_t n) override {
    const uint8_t* b = static_cast<const uint8_t*>(p);
    while (n) {
      u32 put = 0;
      if (R_FAILED(sslConnectionWrite(&conn_, b, uint32_t(n), &put)) || !put) return false;
      b += put;
      n -= put;
    }
    return true;
  }

 private:
  int fd_ = -1, ssl_fd_ = -1;
  SslContext ctx_{};
  SslConnection conn_{};
  bool ctx_ok_ = false, conn_ok_ = false;
};

std::unique_ptr<Stream> Connect(const std::string& host, int port, std::string& error) {
  auto t = std::make_unique<Tls>();
  if (!t->Open(host, port, error)) return nullptr;
  return t;
}

// The network, sockets and TLS for one check or download. Small socket buffers: the game keeps
// most of the memory.
struct Net {
  bool ok = false, offline = false, nifm = false, sockets = false, ssl = false;
  Net() {
    nifm = R_SUCCEEDED(nifmInitialize(NifmServiceType_User));
    NifmInternetConnectionType type;
    u32 strength = 0;
    NifmInternetConnectionStatus status = NifmInternetConnectionStatus(0);
    if (!nifm || R_FAILED(nifmGetInternetConnectionStatus(&type, &strength, &status)) ||
        status != NifmInternetConnectionStatus_Connected) {
      offline = true;
      return;
    }
    SocketInitConfig config = *socketGetDefaultInitConfig();
    config.tcp_tx_buf_size = 0x8000;
    config.tcp_rx_buf_size = 0x10000;
    config.tcp_tx_buf_max_size = 0x20000;
    config.tcp_rx_buf_max_size = 0x40000;
    config.sb_efficiency = 2;
    sockets = R_SUCCEEDED(socketInitialize(&config));
    ssl = sockets && R_SUCCEEDED(sslInitialize(3));
    ok = ssl;
  }
  ~Net() {
    if (ssl) sslExit();
    if (sockets) socketExit();
    if (nifm) nifmExit();
  }
};

struct Aes {
  Aes256Context ctx;
  explicit Aes(const uint8_t key[32]) { aes256ContextCreate(&ctx, key, true); }
  void Encrypt(uint8_t* out, const uint8_t* in) { aes256EncryptBlock(&ctx, out, in); }
};

void Hashes(const std::vector<uint8_t>& xex, uint8_t key[32], uint8_t sha1[20]) {
  static const char label[] = "Pepperland lock 1";  // and its NUL, as tools/lock_nro.py
  Sha256Context sha;
  sha256ContextCreate(&sha);
  sha256ContextUpdate(&sha, label, sizeof label);
  sha256ContextUpdate(&sha, xex.data(), xex.size());
  sha256ContextGetHash(&sha, key);
  sha1CalculateHash(sha1, xex.data(), xex.size());
}

#else  // the PC test build: a local test server over plain TCP, OpenSSL for AES and SHA

class Tcp : public Stream {
 public:
  ~Tcp() override {
    if (fd >= 0) close(fd);
  }
  long Read(void* p, size_t n) override { return long(recv(fd, p, n, 0)); }
  bool Write(const void* p, size_t n) override { return send(fd, p, n, 0) == ssize_t(n); }
  int fd = -1;
};

std::unique_ptr<Stream> Connect(const std::string& host, int port, std::string& error) {
  auto t = std::make_unique<Tcp>();
  t->fd = socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in a{};
  a.sin_family = AF_INET;
  a.sin_port = htons(uint16_t(port));
  if (host != "127.0.0.1" && host != "localhost") {
    error = "the PC test build only reaches a local test server";
    return nullptr;
  }
  inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
  if (connect(t->fd, reinterpret_cast<sockaddr*>(&a), sizeof a)) {
    error = "could not connect to the test server";
    return nullptr;
  }
  return t;
}

struct Net {
  bool ok = true, offline = false;
};

struct Aes {
  EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
  explicit Aes(const uint8_t key[32]) {
    EVP_EncryptInit_ex(ctx, EVP_aes_256_ecb(), nullptr, key, nullptr);
    EVP_CIPHER_CTX_set_padding(ctx, 0);
  }
  ~Aes() { EVP_CIPHER_CTX_free(ctx); }
  void Encrypt(uint8_t* out, const uint8_t* in) {
    int n = 0;
    EVP_EncryptUpdate(ctx, out, &n, in, 16);
  }
};

void Hashes(const std::vector<uint8_t>& xex, uint8_t key[32], uint8_t sha1[20]) {
  static const char label[] = "Pepperland lock 1";
  SHA256_CTX c;
  SHA256_Init(&c);
  SHA256_Update(&c, label, sizeof label);
  SHA256_Update(&c, xex.data(), xex.size());
  SHA256_Final(key, &c);
  SHA1(xex.data(), xex.size(), sha1);
}

#endif

std::string ReleasesUrl() {
  if (const char* test = std::getenv("TBRB_TEST_UPDATE_URL")) return test;
  return kReleases;
}
bool Http() { return std::getenv("TBRB_TEST_UPDATE_URL") != nullptr; }

// --- the jobs -------------------------------------------------------------------------------------

void Check() {
  Set(kChecking);
  Net net;
  if (!net.ok) {
    REXLOG_INFO("update: {}", net.offline ? "not connected to the internet" : "no network here");
    Set(kFailOffline);
    return;
  }
  std::string json, error;
  const bool ok = Get(
      Connect, ReleasesUrl(), {kUserAgent, "Accept: application/vnd.github+json"},
      [&](const uint8_t* p, size_t n) {
        json.append(reinterpret_cast<const char*>(p), n);
        return json.size() < (8u << 20);
      },
      nullptr, error, Http());
  Release r;
  if (!ok || !NewestRelease(json, r)) {
    REXLOG_WARN("update: the check failed: {}", ok ? "no release with a locked .nro" : error);
    Set(ok ? kUpToDate : kFailGitHub);
    return;
  }
  REXLOG_INFO("update: the newest release is {} ({} bytes), this is {}", r.version, r.size,
              TBRB_VERSION_STRING);
  if (CompareVersions(r.version, TBRB_VERSION_STRING) <= 0) {
    Set(kUpToDate);
    return;
  }
  {
    std::lock_guard<std::mutex> lock(g_lock);
    g_found = r;
    g_state = kAvailable;
  }
}

void Install() {
  Release r;
  {
    std::lock_guard<std::mutex> lock(g_lock);
    r = g_found;
  }
  g_percent = 0;
  Set(kDownloading);
  // the key: the game's own default.xex, wherever it is (folder, disc image, Games on Demand)
  std::vector<uint8_t> xex;
  const auto source = rex::filesystem::FindGameSource(g_game_root);
  if (source.kind == rex::filesystem::GameSource::Kind::kNone ||
      !rex::filesystem::ReadGameFile(source, "default.xex", &xex) || xex.empty()) {
    REXLOG_WARN("update: default.xex could not be read from {}", g_game_root.string());
    Set(kFailGame);
    return;
  }
  uint8_t key[32], sha1[20];
  Hashes(xex, key, sha1);
  std::vector<uint8_t>().swap(xex);
  Net net;
  if (!net.ok) {
    Set(kFailOffline);
    return;
  }
  const std::string next = g_nro + ".new", old = g_nro + ".old";
  const std::vector<uint8_t> icon = NroIcon(g_nro);  // the icon chosen when it was made
  FILE* f = std::fopen(next.c_str(), "wb");
  if (!f) {
    REXLOG_WARN("update: could not write {}", next);
    Set(kFailWrite);
    return;
  }
  Aes aes(key);
  Unlocker unlock([&](uint8_t* o, const uint8_t* i) { aes.Encrypt(o, i); }, sha1);
  Inflater inflate(f);
  std::vector<uint8_t> plain;
  std::string error;
  bool write_failed = false;
  bool ok = Get(
      Connect, r.url, {kUserAgent, "Accept: application/octet-stream"},
      [&](const uint8_t* p, size_t n) {
        if (g_stopping.load()) {
          error = "the game is closing";
          return false;
        }
        plain.clear();
        if (!unlock.Feed(p, n, plain, error)) return false;
        if (!inflate.Push(plain.data(), plain.size(), error)) {
          write_failed = error.find("SD card") != std::string::npos;
          return false;
        }
        return true;
      },
      [&](uint64_t got, int64_t total) {
        if (total > 0) g_percent = int(got * 100 / uint64_t(total));
      },
      error, Http());
  plain.clear();
  if (ok) {
    ok = unlock.Finish(plain, error) && inflate.Push(plain.data(), plain.size(), error) &&
         inflate.Finish(unlock.NroSize(), error);
  }
  const bool closed = std::fclose(f) == 0;
  if (ok && !closed) {
    ok = false;
    write_failed = true;
    error = "the SD card could not take the new .nro";
  }
  if (ok && !icon.empty()) {
    std::string icon_error;
    if (!ReplaceNroIcon(next, icon, icon_error)) {
      REXLOG_WARN("update: the icon could not be kept: {}", icon_error);  // the release's own stays
    }
  }
  if (!ok) {
    std::remove(next.c_str());
    REXLOG_WARN("update: {} not installed: {}", r.version, error);
    Set(write_failed ? kFailWrite : kFailDownload);
    return;
  }
  // this .nro becomes .nro.old, the new one takes its name; put back if that fails
  std::remove(old.c_str());
  if (std::rename(g_nro.c_str(), old.c_str()) || std::rename(next.c_str(), g_nro.c_str())) {
    std::rename(old.c_str(), g_nro.c_str());
    std::remove(next.c_str());
    REXLOG_WARN("update: the new .nro could not take the old one's place");
    Set(kFailWrite);
    return;
  }
  g_percent = 100;
  REXLOG_INFO("update: {} installed in {} ({} bytes), the old one kept as {}", r.version, g_nro,
              unlock.NroSize(), old);
  Set(kInstalled);
}

// The check at start, on the worker: a newer version makes the main menu say so; a failure stays
// quiet (a look from the menu asks again).
void AutoCheck() {
  Check();
  if (Current() == kAvailable) g_notify = true;
  if (Current() != kAvailable && Current() != kUpToDate) Set(kIdle);
}

void* WorkerMain(void*) {
  TbrbPreferCore3("update");
  std::unique_lock<std::mutex> lock(g_jobs);
  for (;;) {
    const auto ready = [] { return g_stop || g_job != nullptr; };
    if (g_auto_check) {
      g_jobs_cv.wait_until(lock, g_auto_at, ready);
    } else {
      g_jobs_cv.wait(lock, ready);
    }
    if (g_stop) break;
    void (*job)() = g_job;
    if (!job && !(g_auto_check && std::chrono::steady_clock::now() >= g_auto_at)) continue;
    g_job = nullptr;
    // A look from the menu before the check at start replaces it.
    g_auto_check = false;
    g_busy = true;
    lock.unlock();
    if (job) {
      job();
    } else {
      AutoCheck();
    }
    lock.lock();
    g_busy = false;
  }
  return nullptr;
}

// Under g_jobs. False if the worker could not be made (updates then stay off for this run).
bool EnsureWorker() {
  if (g_worker_made) return true;
  if (g_worker_failed || g_stop) return false;
  // 256 KB of stack, the same on the PC test build: a download holds a 16 KB network buffer and a
  // 64 KB unpacking buffer at once (libnx's default is 128 KB).
  pthread_attr_t attr;
  pthread_attr_init(&attr);
  pthread_attr_setstacksize(&attr, 256 * 1024);
  const int rc = pthread_create(&g_worker, &attr, WorkerMain, nullptr);
  pthread_attr_destroy(&attr);
  if (rc != 0) {
    g_worker_failed = true;
    REXLOG_WARN("update: no worker thread ({}); updates are off for this run", rc);
    return false;
  }
  g_worker_made = true;
  return true;
}

void Run(void (*job)()) {
  std::lock_guard<std::mutex> lock(g_jobs);
  if (g_busy || g_job || g_stop || !EnsureWorker()) return;
  g_job = job;
  g_jobs_cv.notify_one();
}

}  // namespace

void TbrbUpdateConfigure(const std::filesystem::path& game_data_root) {
  g_game_root = game_data_root;
#ifdef __SWITCH__
  g_nro = rex::filesystem::GetExecutablePath().string();
#else
  if (const char* nro = std::getenv("TBRB_TEST_UPDATE_NRO")) g_nro = nro;
#endif
  const bool from_nro = g_nro.size() > 4 && g_nro.compare(g_nro.size() - 4, 4, ".nro") == 0;
#ifndef __SWITCH__
  const bool usable = from_nro && Http();
#else
  const bool usable = from_nro;
#endif
  Set(usable ? kIdle : kOff);
  REXLOG_INFO("update: {} ({})", usable ? "available" : "not available here",
              g_nro.empty() ? std::string("no .nro") : g_nro);
}

void TbrbUpdateStart(std::function<void()> quit) {
  g_quit = std::move(quit);
  if (Current() != kIdle || !REXCVAR_GET(tbrb_update_check)) return;
  std::lock_guard<std::mutex> lock(g_jobs);
  // After the game's start: the logos and the first loading come first.
  g_auto_check = true;
  g_auto_at = std::chrono::steady_clock::now() + std::chrono::seconds(20);
  if (EnsureWorker()) g_jobs_cv.notify_one();
}

void TbrbUpdateStop() {
  bool join = false;
  {
    std::lock_guard<std::mutex> lock(g_jobs);
    g_stop = true;
    g_stopping = true;
    g_jobs_cv.notify_all();
    // A download in progress stops at its next block; one stuck on the network is left to the
    // end of the process rather than holding up the close.
    join = g_worker_made && !g_busy;
  }
  if (join) pthread_join(g_worker, nullptr);
}

int TbrbUpdateState() { return int(Current()); }

void TbrbUpdateOpen() {
  switch (Current()) {
    case kIdle:
    case kUpToDate:
    case kFailOffline:
    case kFailGitHub:
      Run(Check);
      break;
    case kFailDownload:
    case kFailWrite:
    case kFailGame:
      Set(kAvailable);  // the dialog asks again
      break;
    default:
      break;
  }
}

int TbrbUpdateAct() {
  switch (Current()) {
    case kAvailable:
      Run(Install);
      return 1;
    case kInstalled:
      // The game closes as it does from the HOME menu; the player opens the new version from the
      // Homebrew Menu. An automatic restart would need the process to return to hbloader, which
      // this runtime cannot do safely (windowed_app_main_switch.cpp: it ends the process instead).
      REXLOG_INFO("update: closing the game so the new version opens next time");
      if (g_quit) g_quit();
      return 1;
    default:
      return 0;
  }
}

int TbrbUpdateNotify() { return g_notify.exchange(false) ? 1 : 0; }

int TbrbUpdatePercent() { return std::min(100, std::max(0, g_percent.load())); }

int TbrbUpdateVersionPart(int index) {
  if (index >= 3) return Part(TBRB_VERSION_STRING, index - 3);
  std::lock_guard<std::mutex> lock(g_lock);
  return Part(g_found.version, index);
}
