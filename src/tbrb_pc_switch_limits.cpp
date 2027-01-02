// PC test build only: the Switch's libnx limits that the PC's C library doesn't have, so the PC
// build can show what the console would do.
//
// pthread_detach: libnx leaves newlib's detach hook out, so on the Switch pthread_detach answers
// ENOSYS ("Function not implemented") and std::thread::detach throws std::system_error, which
// ends the game (1.0.0's first build: a black screen right after the start, at the updater's
// detached thread). With TBRB_TEST_SWITCH_LIMITS=1 the PC build answers the same, so a detach
// anywhere in the port shows up in a PC run. Without it, the C library's own is used.
//
// The thread limit: Horizon lets an application have 96 threads, and a thread that has ended still
// counts until it is joined (1.2.0 with about a hundred song packages: every package opened left
// one behind, and songs froze when the game could not start its audio threads).
// TBRB_TEST_THREAD_LIMIT=N makes pthread_create answer EAGAIN once N threads are neither running
// nor joined, and prints the count as it grows. The PC's graphics driver and audio library make
// threads the console doesn't have, so only the port's and the SDK's are counted.
#if defined(TBRB_PC_TEST) && !defined(__SWITCH__)

#include <dlfcn.h>
#include <pthread.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <set>

extern "C" int pthread_detach(pthread_t thread) {
  static const bool switch_limits = [] {
    const char* v = std::getenv("TBRB_TEST_SWITCH_LIMITS");
    return v && *v && *v != '0';
  }();
  if (switch_limits) {
    std::fprintf(stderr, "[switch limits] pthread_detach: ENOSYS, as libnx answers\n");
    return ENOSYS;
  }
  using Fn = int (*)(pthread_t);
  static const Fn real = reinterpret_cast<Fn>(dlsym(RTLD_NEXT, "pthread_detach"));
  return real ? real(thread) : ENOSYS;
}

namespace {
int ThreadLimit() {
  static const int limit = [] {
    const char* v = std::getenv("TBRB_TEST_THREAD_LIMIT");
    return v ? std::atoi(v) : 0;
  }();
  return limit;
}

// A library can make a thread before this file's own globals are ready: made on first use.
std::mutex g_threads_mutex;  // (constant-initialized)
std::set<pthread_t>& Threads() {  // made and not joined yet
  static auto* threads = new std::set<pthread_t>;
  return *threads;
}
size_t g_threads_peak = 0, g_threads_made = 0;

// Made by a library the console doesn't have (Mesa's llvmpipe, ALSA, SDL's PC side...)?
bool FromPcLibrary(void* caller) {
  Dl_info info{};
  if (!dladdr(caller, &info) || !info.dli_fname) return true;
  const char* f = info.dli_fname;
  return !std::strstr(f, "tbrb") && !std::strstr(f, "rex") && !std::strstr(f, "libstdc++");
}

void Joined(pthread_t thread) {
  std::lock_guard<std::mutex> lock(g_threads_mutex);
  Threads().erase(thread);
}
}  // namespace

extern "C" int pthread_create(pthread_t* thread, const pthread_attr_t* attr, void* (*start)(void*),
                              void* arg) {
  using Fn = int (*)(pthread_t*, const pthread_attr_t*, void* (*)(void*), void*);
  static const Fn real = reinterpret_cast<Fn>(dlsym(RTLD_NEXT, "pthread_create"));
  if (!ThreadLimit() || FromPcLibrary(__builtin_return_address(0))) {
    return real(thread, attr, start, arg);
  }
  std::lock_guard<std::mutex> lock(g_threads_mutex);
  if (Threads().size() >= size_t(ThreadLimit())) {
    std::fprintf(stderr, "[switch limits] pthread_create: no thread, %zu of %d in use\n",
                 Threads().size(), ThreadLimit());
    return EAGAIN;
  }
  const int rc = real(thread, attr, start, arg);
  if (rc == 0) {
    Threads().insert(*thread);
    ++g_threads_made;
    if (Threads().size() > g_threads_peak) g_threads_peak = Threads().size();
    std::fprintf(stderr, "[switch limits] threads: %zu in use, peak %zu, %zu made\n",
                 Threads().size(), g_threads_peak, g_threads_made);
  }
  return rc;
}

extern "C" int pthread_join(pthread_t thread, void** result) {
  using Fn = int (*)(pthread_t, void**);
  static const Fn real = reinterpret_cast<Fn>(dlsym(RTLD_NEXT, "pthread_join"));
  // Forgotten before the join: the C library can give the same id to a new thread right after.
  if (ThreadLimit()) Joined(thread);
  return real(thread, result);
}

extern "C" int pthread_tryjoin_np(pthread_t thread, void** result) {
  using Fn = int (*)(pthread_t, void**);
  static const Fn real = reinterpret_cast<Fn>(dlsym(RTLD_NEXT, "pthread_tryjoin_np"));
  if (!ThreadLimit()) return real(thread, result);
  std::lock_guard<std::mutex> lock(g_threads_mutex);  // the same, with no thread made meanwhile
  const int rc = real(thread, result);
  if (rc == 0) Threads().erase(thread);
  return rc;
}

// pthread_exit: newlib's just ends the thread. glibc's unwinds its stack first, which runs the
// destructors of everything on it, so a leak the console has can be missing on the PC (1.2.0:
// every guest thread that ended kept its XThread, held by a local of XThread::Exit).
extern "C" void pthread_exit(void* result) {
  using Fn = void (*)(void*);
  static const Fn real = reinterpret_cast<Fn>(dlsym(RTLD_NEXT, "pthread_exit"));
  if (ThreadLimit()) {
    syscall(SYS_exit, 0);
  }
  real(result);
  __builtin_unreachable();
}

#endif
