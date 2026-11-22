// Network imports this game needs to behave offline. The facts behind them were found by the Linux
// port of this game (magical-mystery-recomp, known issues KI-11 and KI-12); the code is this port's.
//
// - The game's UDP layer issues overlapped WSARecvFrom and polls WSAGetOverlappedResult. The SDK's
//   versions make that poll spin forever once a party exists. Model "no packet ever arrives":
//   the receive is pending, and the poll says it is still incomplete.
//   Like the console, starting that pending receive clears the event of its OVERLAPPED (the 9th
//   argument, on the stack; the SDK's prototype is missing lpFromlen, the 8th), so the game's
//   network thread then sleeps in WSAWaitForMultipleEvents (10 ms at a time) instead of finding it
//   set. Until 0.0.26 the event stayed signalled and the SDK's WSAWaitForMultipleEvents also
//   returned 0 ("event 0 signalled") on a timeout (fixed in the SDK patch): once a band was formed
//   that thread went round its loop about 20,000 times a second, a quarter of a core on the PC.
// - Every band user gets a 16-byte id from XNetRandom. The SDK fills it with a constant, so the
//   pre-allocated remote users match the local player's slot, the song-sync panel waits for song
//   lists that never come, and the song list stays empty. Return real random bytes.
//
// The SDK's versions are wrapped at link time (--wrap, see CMakeLists.txt): a second definition
// would lose to the SDK's, which the linker meets first, so the game's calls are redirected here.
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>

#include <fmt/format.h>

#include <rex/kernel/xboxkrnl/threading.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>
#include <rex/system/xthread.h>

#ifdef __SWITCH__
#include <switch.h>
#endif

namespace {
constexpr uint32_t kSocketError = 0xFFFFFFFFu;  // SOCKET_ERROR
constexpr uint32_t kWsaIoPending = 997;         // WSA_IO_PENDING
constexpr uint32_t kWsaIoIncomplete = 996;      // WSA_IO_INCOMPLETE

void FillRandom(uint8_t* out, size_t length) {
#ifdef __SWITCH__
  randomGet(out, length);  // libnx: the system's CSPRNG
#else
  static std::random_device device;
  for (size_t i = 0; i < length; ++i) out[i] = static_cast<uint8_t>(device());
#endif
}
}  // namespace

REX_EXTERN(__wrap___imp__NetDll_WSARecvFrom) {
#if defined(TBRB_PC_TEST)
  {
    static std::atomic<int> logged{0};
    if (logged.fetch_add(1) < 6) {
      auto load = [base](uint32_t a) {
        return a ? (uint32_t(base[a]) << 24 | uint32_t(base[a + 1]) << 16 |
                    uint32_t(base[a + 2]) << 8 | uint32_t(base[a + 3]))
                 : 0u;
      };
      const uint32_t sp = ctx.r1.u32;
      const uint32_t ov = load(sp + 0x54);
      REXLOG_INFO("net test: WSARecvFrom r9 {:08X} r10 {:08X} (*r10 {}) overlapped? {:08X} (event "
                  "{:08X}) stack+0x5C {:08X}",
                  ctx.r9.u32, ctx.r10.u32, load(ctx.r10.u32), ov, load(ov ? ov + 16 : 0),
                  load(sp + 0x5C));
    }
  }
#endif
  // lpOverlapped: the 9th argument, at r1 + 0x54; its event handle is at +16.
  auto load32 = [base](uint32_t a) {
    return uint32_t(base[a]) << 24 | uint32_t(base[a + 1]) << 16 | uint32_t(base[a + 2]) << 8 |
           uint32_t(base[a + 3]);
  };
  const uint32_t overlapped = load32(ctx.r1.u32 + 0x54);
  if (overlapped) {
    const uint32_t event = load32(overlapped + 16);
    if (event) rex::kernel::xboxkrnl::xeNtClearEvent(event);
  }
  rex::system::XThread::SetLastError(kWsaIoPending);
  ctx.r3.u64 = kSocketError;
}

REX_EXTERN(__wrap___imp__NetDll_WSAGetOverlappedResult) {
#if defined(TBRB_PC_TEST)
  {
    static std::atomic<uint64_t> calls{0};
    const uint64_t n = ++calls;
    if (n <= 4 || (n & (n - 1)) == 0) {
      auto load = [base](uint32_t a) {
        return a ? (uint32_t(base[a]) << 24 | uint32_t(base[a + 1]) << 16 |
                    uint32_t(base[a + 2]) << 8 | uint32_t(base[a + 3]))
                 : 0u;
      };
      REXLOG_INFO("net test: WSAGetOverlappedResult #{} r3 {:08X} r4 {:08X} r5 {:08X} (event "
                  "{:08X}) r6 {:08X} r7 {} lr {:08X}",
                  n, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, load(ctx.r5.u32 ? ctx.r5.u32 + 16 : 0),
                  ctx.r6.u32, ctx.r7.u32, uint32_t(ctx.lr));
    }
  }
#endif
  (void)base;
  rex::system::XThread::SetLastError(kWsaIoIncomplete);
  ctx.r3.u64 = 0;  // FALSE
}

#if defined(TBRB_PC_TEST)
// PC test: what the game's network thread waits for (count, timeout) and how the waits end.
extern "C" REX_FUNC(__real___imp__NetDll_WSAWaitForMultipleEvents);
REX_EXTERN(__wrap___imp__NetDll_WSAWaitForMultipleEvents) {
  static std::atomic<uint64_t> calls{0}, last_report{0};
  static std::atomic<uint32_t> last_count{0}, last_timeout{0}, last_result{0};
  const uint32_t count = ctx.r3.u32, timeout = ctx.r6.u32;
  __real___imp__NetDll_WSAWaitForMultipleEvents(ctx, base);
  {
    static std::atomic<uint64_t> logged{0};
    const uint64_t k = ++logged;
    if (count >= 1 && (k <= 6 || (k & (k - 1)) == 0)) {
      const uint32_t a = ctx.r4.u32;
      std::string handles;
      for (uint32_t i = 0; i < count && i < 8; ++i) {
        const uint32_t h = uint32_t(base[a + i * 4]) << 24 | uint32_t(base[a + i * 4 + 1]) << 16 |
                           uint32_t(base[a + i * 4 + 2]) << 8 | uint32_t(base[a + i * 4 + 3]);
        handles += fmt::format(" {:08X}", h);
      }
      REXLOG_INFO("net test: wait #{} on {} events:{}, timeout {}, lr {:08X} -> {:#x}", k, count,
                  handles, timeout, uint32_t(ctx.lr), ctx.r3.u32);
    }
  }
  last_count = count;
  last_timeout = timeout;
  last_result = ctx.r3.u32;
  const uint64_t n = ++calls;
  const uint64_t now = uint64_t(std::chrono::duration_cast<std::chrono::seconds>(
                                    std::chrono::steady_clock::now().time_since_epoch())
                                    .count());
  uint64_t last = last_report.load();
  if (now >= last + 10 && last_report.compare_exchange_strong(last, now)) {
    REXLOG_INFO("net test: WSAWaitForMultipleEvents {} calls so far, last {} events, timeout {} "
                "ms, result {:#x}",
                n, count, timeout, ctx.r3.u32);
  }
}
#endif

#if defined(TBRB_PC_TEST)
extern "C" REX_FUNC(__real___imp__NetDll_WSASetEvent);
REX_EXTERN(__wrap___imp__NetDll_WSASetEvent) {
  static std::atomic<uint64_t> calls{0};
  const uint64_t n = ++calls;
  if (n <= 6 || (n & (n - 1)) == 0) {
    REXLOG_INFO("net test: WSASetEvent #{} {:08X} lr {:08X}", n, ctx.r3.u32, uint32_t(ctx.lr));
  }
  __real___imp__NetDll_WSASetEvent(ctx, base);
}
extern "C" REX_FUNC(__real___imp__NetDll_WSAResetEvent);
REX_EXTERN(__wrap___imp__NetDll_WSAResetEvent) {
  static std::atomic<uint64_t> calls{0};
  const uint64_t n = ++calls;
  if (n <= 6 || (n & (n - 1)) == 0) {
    REXLOG_INFO("net test: WSAResetEvent #{} {:08X} lr {:08X}", n, ctx.r3.u32, uint32_t(ctx.lr));
  }
  __real___imp__NetDll_WSAResetEvent(ctx, base);
}
#endif

// r3 = caller, r4 = buffer, r5 = length
REX_EXTERN(__wrap___imp__NetDll_XNetRandom) {
  const uint32_t buffer = ctx.r4.u32;
  const uint32_t length = ctx.r5.u32;
  if (buffer != 0 && length != 0) FillRandom(base + buffer, length);
  ctx.r3.u64 = 0;
}
