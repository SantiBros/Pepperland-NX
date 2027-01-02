// thread_join_check.cpp: the SDK's threads give their place back when they end (1.2.1).
//
// Horizon gives an application 96 threads, and one that has ended counts until it is joined. This
// makes thousands of short rex::thread::Thread, as the game does for every song package it opens,
// from several threads at once: ended by returning, by Thread::Exit, waited on once, twice or not
// at all, made suspended, and touched after they ended. It counts the threads made and not joined
// (its own pthread_create/pthread_join, as the console's kernel counts them): never more than the
// limit, and none lost at the end.
//
//   clang++ -std=c++23 -O1 -g -rdynamic -I<sdk>/include -I<sdk>/thirdparty/fmt/include \
//     tools/checks/thread_join_check.cpp -L<sdk>/out/linux-amd64 -lrexruntime -ldl -o /tmp/tjc
#include <dlfcn.h>
#include <pthread.h>

#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <memory>
#include <mutex>
#include <set>
#include <thread>
#include <vector>

#include <rex/thread.h>
#include <rex/thread/when_ended.h>

namespace {
constexpr size_t kLimit = 96;
std::mutex g_mutex;
std::set<pthread_t>& Open() {  // a library can make a thread before this file's globals are ready
  static auto* open = new std::set<pthread_t>;
  return *open;
}
std::atomic<size_t> g_actions{0};  // rex::thread::RunWhenEnded
size_t g_peak = 0, g_made = 0, g_refused = 0, g_bad_joins = 0;
}  // namespace

extern "C" int pthread_create(pthread_t* t, const pthread_attr_t* a, void* (*f)(void*), void* arg) {
  static const auto real = reinterpret_cast<int (*)(pthread_t*, const pthread_attr_t*, void* (*)(void*), void*)>(
      dlsym(RTLD_NEXT, "pthread_create"));
  std::lock_guard<std::mutex> lock(g_mutex);
  if (Open().size() >= kLimit) return ++g_refused, EAGAIN;
  const int rc = real(t, a, f, arg);
  if (rc == 0) Open().insert(*t), ++g_made, g_peak = std::max(g_peak, Open().size());
  return rc;
}
extern "C" int pthread_join(pthread_t t, void** r) {
  static const auto real = reinterpret_cast<int (*)(pthread_t, void**)>(dlsym(RTLD_NEXT, "pthread_join"));
  {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!Open().erase(t)) ++g_bad_joins;  // joined twice: on the console, a double free
  }
  return real(t, r);
}
extern "C" int pthread_tryjoin_np(pthread_t t, void** r) {
  static const auto real = reinterpret_cast<int (*)(pthread_t, void**)>(dlsym(RTLD_NEXT, "pthread_tryjoin_np"));
  std::lock_guard<std::mutex> lock(g_mutex);
  const int rc = real(t, r);
  if (rc == 0 && !Open().erase(t)) ++g_bad_joins;
  return rc;
}

int main() {
  using rex::thread::Thread;
  using namespace std::chrono_literals;
  const std::set<pthread_t> before = [] {  // a library's own, made at start and never ended
    std::lock_guard<std::mutex> lock(g_mutex);
    return Open();
  }();
  std::atomic<int> ran{0}, failed{0};
  const auto maker = [&](int seed, int rounds) {
    std::vector<std::unique_ptr<Thread>> kept;  // as the game keeps handles of ended threads
    for (int i = 0; i < rounds; ++i) {
      const int kind = (i + seed) % 6;
      Thread::CreationParameters p;
      p.stack_size = 1024 * 1024;
      p.create_suspended = kind == 2 || kind == 5;
      auto t = Thread::Create(p, [&ran, kind] {
        ++ran;
        // What a guest thread leaves for later: its own object (XThread::Exit).
        if (kind == 1 || kind == 4) rex::thread::RunWhenEnded([] { ++g_actions; });
        if (kind == 1 || kind == 4) Thread::Exit(7);
      });
      if (!t) { ++failed; continue; }
      if (p.create_suspended) t->Resume();
      if (kind == 3 || kind == 4) rex::thread::Wait(t.get(), false);
      if (kind == 4) rex::thread::Wait(t.get(), false);  // waited on twice
      if (kind == 5) {  // ended, and joined by the next one made: still safe to touch
        while (rex::thread::Wait(t.get(), false, 0ms) != rex::thread::WaitResult::kSuccess) std::this_thread::yield();
        t->set_name("ended");
        t->set_priority(0);
        t->set_affinity_mask(1);
        t->QueueUserCallback([] {});
        t->Suspend();
      }
      kept.push_back(std::move(t));
    }
    std::this_thread::sleep_for(100ms);
    rex::thread::Sleep(100ms);
    if (!kept.empty()) kept.back()->name();
    static std::mutex hold; std::lock_guard<std::mutex> l(hold);
    static auto* all = new std::vector<std::vector<std::unique_ptr<Thread>>>;
    all->push_back(std::move(kept));
  };
  constexpr int kMakers = 4, kRounds = 3000;
  std::vector<std::thread> makers;
  for (int m = 0; m < kMakers; ++m) makers.emplace_back(maker, m, kRounds);
  for (auto& m : makers) m.join();
  Thread::CreationParameters p;
  auto last = Thread::Create(p, [] {});  // joins what is left
  rex::thread::Wait(last.get(), false);
  std::lock_guard<std::mutex> lock(g_mutex);
  const bool ok = ran == kMakers * kRounds && !failed && !g_bad_joins && Open() == before &&
                  g_actions == size_t(kMakers * kRounds / 3);
  std::printf("%zu threads made, peak %zu of %zu, %zu refused and tried again, %d failed, %zu joined twice, "
              "%zu left (%zu of them from before the test), %zu of %d things left run: %s\n", g_made, g_peak, kLimit, g_refused, failed.load(), g_bad_joins, Open().size(),
              before.size(), g_actions.load(), kMakers * kRounds / 3, ok ? "PASS" : "FAIL");
  std::fflush(stdout);
  _exit(ok ? 0 : 1);
}
