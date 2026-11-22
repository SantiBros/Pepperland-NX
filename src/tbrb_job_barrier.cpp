// The game's job barrier (sub_82646F68), used by the audio mixer's worker threads.
//
// The original: if the barrier is enabled (object+304), the thread sets its byte in an 8-byte gate
// (its slot is the byte at r13+268), builds the pattern of the participants that take part (one
// byte per non-zero word at object+308..+328), and spins until the gate equals that pattern; the
// thread that sees it complete zeroes the gate, and a thread that sees the gate at zero leaves.
//
// The gate has no generation: a thread that completes a round and comes straight back for the next
// one sets its byte again before a slower participant has looked at the gate. That one then never
// sees zero nor the full pattern, and the next round waits for it forever. In the PC test build the
// two job threads sat in this loop for good, the audio mixer (sub_82648278) waited on them, no audio
// frame was ever submitted and a song never started. On the Switch the port's spin handling makes a
// waiting thread yield and sleep, which leaves a longer window for the same loss.
//
// Here each round is counted on the host: the guest still sees its bytes set and the gate zeroed
// when the round completes, but a thread waits for its round's number to change, so an early
// arrival in the next round cannot hide the release from it.
#include <bit>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <unordered_map>

#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>

namespace {

uint32_t LoadBE32(const uint8_t* base, uint32_t address) {
  uint32_t v;
  std::memcpy(&v, base + address, 4);
  return std::byteswap(v);
}

struct Round {
  uint64_t number = 0;
  uint32_t arrived = 0;
  uint32_t expected = 0;
  std::condition_variable done;
};

std::mutex g_mutex;
std::unordered_map<uint32_t, Round> g_rounds;
uint64_t g_completed = 0;
uint64_t g_waits_over_100ms = 0;

}  // namespace

// Rounds completed and waits that took longer than 100 ms, for the heartbeat.
void TbrbJobBarrierCounts(uint64_t* completed, uint64_t* slow) {
  std::lock_guard<std::mutex> lock(g_mutex);
  *completed = g_completed;
  *slow = g_waits_over_100ms;
}

REX_HOOK_RAW(sub_82646F68) {
  const uint32_t object = ctx.r3.u32;
  const uint32_t gate = ctx.r4.u32;
  if (!LoadBE32(base, object + 304)) return;
  const uint32_t participant = base[ctx.r13.u32 + 268] & 7;

  std::unique_lock<std::mutex> lock(g_mutex);
  Round& round = g_rounds[gate];
  if (!round.arrived) {
    round.expected = 0;
    for (uint32_t i = 0; i < 6; ++i) {
      if (LoadBE32(base, object + 308 + i * 4)) round.expected |= 1u << i;
    }
    // A participant that is not listed still counts once it arrives.
    round.expected |= 1u << participant;
  }
  round.arrived |= 1u << participant;
  base[gate + participant] = 1;
  if ((round.arrived & round.expected) == round.expected) {
    std::memset(base + gate, 0, 8);
    round.arrived = 0;
    ++round.number;
    ++g_completed;
    lock.unlock();
    round.done.notify_all();
    return;
  }
  const uint64_t mine = round.number;
  const auto start = std::chrono::steady_clock::now();
  bool slow = false;
  while (round.number == mine) {
    round.done.wait_for(lock, std::chrono::milliseconds(100));
    if (!slow && round.number == mine &&
        std::chrono::steady_clock::now() - start > std::chrono::milliseconds(100)) {
      slow = true;
      ++g_waits_over_100ms;
    }
  }
}
