// PC test build only: the Switch's libnx limits that the PC's C library doesn't have, so the PC
// build can show what the console would do.
//
// pthread_detach: libnx leaves newlib's detach hook out, so on the Switch pthread_detach answers
// ENOSYS ("Function not implemented") and std::thread::detach throws std::system_error, which
// ends the game (1.0.0's first build: a black screen right after the start, at the updater's
// detached thread). With TBRB_TEST_SWITCH_LIMITS=1 the PC build answers the same, so a detach
// anywhere in the port shows up in a PC run. Without it, the C library's own is used.
#if defined(TBRB_PC_TEST) && !defined(__SWITCH__)

#include <dlfcn.h>
#include <pthread.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>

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

#endif
