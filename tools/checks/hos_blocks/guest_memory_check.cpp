// guest_memory_check.cpp: how many kernel memory blocks the guest's memory takes on the Switch.
//
// Horizon describes a process's memory with blocks (one per run of pages with the same state) from a
// pool of 20,000 for the application. With the pool empty every call that maps memory fails with
// 2001-0103 (0xCE01), the graphics driver's too, and the console ends up frozen: 1.2.0 with
// about a hundred song packages.
//
// This runs the SDK's real guest_memory_switch.cpp on a PC over an emulated block table, with the
// merging rules of the kernel (Atmosphere's KMemoryBlockManager: what each mapping call starts never
// merges with what is before it), and replays the memory calls of a real session of the PC build.
//
//   g++ -std=c++20 -O2 -D__SWITCH__ -Itools/checks/hos_blocks -I<sdk>/src/core \
//     tools/checks/hos_blocks/guest_memory_check.cpp -o /tmp/gmc && /tmp/gmc SESSION.trace
//
// The trace is what the PC test build writes with REX_GM_TRACE=SESSION.trace. Run it with
// TBRB_TEST_THREAD_LIMIT=95 too, so its threads end as the console's do. With 97 packages it took
// 1401 page tables when only the ended threads were given back; since 1.2.1 it is 269, 8 more than
// before any package is opened.
//
// A trace line: "<seconds> <op> <window address> <length> <access> <offset>", hexadecimal; op is V
// (view), C (commit), R (reserve), D (decommit), P (protect).
#include <malloc.h>
#include <sys/mman.h>

#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>

#include "switch.h"

namespace sim {
constexpr u64 kPage = 0x1000;
constexpr size_t kPool = 20000;
constexpr size_t kMaxTables = 600;  // the console failed at about 900
enum State { kFree, kHeap, kCode, kView };
enum { kNormal = 1, kLocked = 2 };  // "disable merge" marks, both on the left edge

struct Block {
  u64 end;
  int state, perm, locked, nomerge;
  bool Same(const Block& b) const { return state == b.state && perm == b.perm && locked == b.locked; }
};
std::map<u64, Block> g_blocks;
size_t g_peak = 0, g_failed = 0;
size_t g_pool = kPool;

void Split(u64 at) {
  auto it = std::prev(g_blocks.upper_bound(at));
  if (it->first == at) return;
  Block right = it->second;
  right.nomerge = 0;  // the marks belong to the left edge
  it->second.end = at;
  g_blocks.emplace(at, right);
}

Result Update(u64 at, u64 size, int state, int perm, int locked, int set, int clear) {
  if (g_blocks.size() + 2 > g_pool) {
    ++g_failed;
    return 0xCE01;
  }
  if (!g_blocks.count(at)) Split(at);
  if (!g_blocks.count(at + size)) Split(at + size);
  for (auto it = g_blocks.find(at); it != g_blocks.end() && it->first < at + size; ++it) {
    it->second.state = state;
    it->second.perm = perm;
    it->second.locked = locked;
    if (it->first == at) it->second.nomerge |= set;
    it->second.nomerge &= ~clear;
  }
  auto it = g_blocks.find(at);
  if (it != g_blocks.begin()) --it;
  while (true) {
    auto next = std::next(it);
    if (next == g_blocks.end() || it->first > at + size) break;
    if (it->second.Same(next->second) && !next->second.nomerge) {
      it->second.end = next->second.end;
      g_blocks.erase(next);
    } else {
      it = next;
    }
  }
  if (g_blocks.size() > g_peak) g_peak = g_blocks.size();
  return 0;
}

// The program's heap: one region, first fit, a header before each piece, as newlib's.
constexpr size_t kHeapSize = 0xC0000000;
u64 g_heap = 0;
std::map<u64, u64> g_free;   // start -> end
std::map<void*, std::pair<u64, u64>> g_used;
size_t g_heap_bytes = 0, g_heap_peak = 0;

void* Memalign(size_t align, size_t size) {
  for (auto& [start, end] : g_free) {
    const u64 p = (start + 16 + align - 1) & ~u64(align - 1);
    const u64 stop = (p + size + 15) & ~u64(15);
    if (stop > end) continue;
    const u64 from = p - 16, old_start = start, old_end = end;
    g_free.erase(old_start);
    if (from > old_start) g_free[old_start] = from;
    if (stop < old_end) g_free[stop] = old_end;
    g_used[reinterpret_cast<void*>(p)] = {from, stop};
    g_heap_bytes += stop - from;
    if (g_heap_bytes > g_heap_peak) g_heap_peak = g_heap_bytes;
    return reinterpret_cast<void*>(p);
  }
  return nullptr;
}
void Free(void* p) {
  auto it = g_used.find(p);
  if (it == g_used.end()) abort();
  auto [from, stop] = it->second;
  g_used.erase(it);
  g_heap_bytes -= stop - from;
  auto next = g_free.lower_bound(from);
  if (next != g_free.end() && next->first == stop) { stop = next->second; next = g_free.erase(next); }
  if (next != g_free.begin()) {
    auto prev = std::prev(next);
    if (prev->second == from) { prev->second = stop; return; }
  }
  g_free[from] = stop;
}

// The page tables the blocks need. A 2 MB region mapped whole, and aligned, is one entry of the table
// above it; any other region with something mapped needs a table of its own, a 4 KB page from a pool
// that all the programs of the console share.
size_t PageTables() {
  constexpr u64 kBig = 0x200000;
  size_t tables = 0;
  u64 last = ~u64(0);
  for (auto& [start, b] : g_blocks) {
    if (b.state == kFree) continue;
    for (u64 r = start & ~(kBig - 1); r < b.end; r += kBig) {
      const bool whole = start <= r && b.end >= r + kBig;
      if (!whole && r != last) ++tables, last = r;
    }
  }
  return tables;
}

u64 g_next_aslr = 0x300000000000ull;
std::map<u64, u64> g_view_source;  // window page -> what it shows, to check every page is right
}  // namespace sim

Handle envGetOwnProcessHandle() { return 1; }
void virtmemLock() {}
void virtmemUnlock() {}
void* virtmemFindAslr(size_t size, size_t guard) {
  const u64 a = sim::g_next_aslr;
  sim::g_next_aslr += size + guard;
  return reinterpret_cast<void*>(a);
}
void* virtmemFindCodeMemory(size_t size, size_t guard) {
  // libnx takes a random free place in the code region, 64 GB or more.
  static u64 seed = 0x9E3779B97F4A7C15ull;
  while (true) {
    seed ^= seed << 13, seed ^= seed >> 7, seed ^= seed << 17;
    const u64 a = 0x200000000000ull + (seed % 0x1000000000ull & ~u64(guard - 1));
    auto it = std::prev(sim::g_blocks.upper_bound(a));
    if (it->second.state == sim::kFree && it->second.end >= a + size) return reinterpret_cast<void*>(a);
  }
}
VirtmemReservation* virtmemAddReservation(void*, size_t) { static VirtmemReservation r; return &r; }
void virtmemRemoveReservation(VirtmemReservation*) {}
Result svcMapProcessCodeMemory(Handle, u64 dst, u64 src, u64 size) {
  if (sim::g_blocks.size() + 6 > sim::g_pool) { ++sim::g_failed; return 0xCE01; }
  sim::Update(src, size, sim::kHeap, 0, 1, sim::kLocked, 0);
  return sim::Update(dst, size, sim::kCode, 0, 0, sim::kNormal, 0);
}
Result svcUnmapProcessCodeMemory(Handle, u64 dst, u64 src, u64 size) {
  sim::Update(dst, size, sim::kFree, 0, 0, 0, sim::kNormal);
  return sim::Update(src, size, sim::kHeap, 3, 0, 0, sim::kLocked);
}
Result svcSetProcessMemoryPermission(Handle, u64 addr, u64 size, u32 perm) {
  auto it = std::prev(sim::g_blocks.upper_bound(addr));
  if (it->second.state != sim::kCode) return 0xD401;  // as the console answers for a view
  return sim::Update(addr, size, sim::kCode, perm, 0, 0, 0);
}
Result svcMapProcessMemory(void* dst, Handle, u64 src, u64 size) {
  const u64 d = reinterpret_cast<u64>(dst);
  for (u64 o = 0; o < size; o += sim::kPage) {
    if (sim::g_view_source.count(d + o)) return 0xD401;  // something is mapped there
  }
  const Result rc = sim::Update(d, size, sim::kView, 3, 0, sim::kNormal, 0);
  if (rc == 0) for (u64 o = 0; o < size; o += sim::kPage) sim::g_view_source[d + o] = src + o;
  return rc;
}
Result svcUnmapProcessMemory(void* dst, Handle, u64 src, u64 size) {
  const u64 d = reinterpret_cast<u64>(dst);
  for (u64 o = 0; o < size; o += sim::kPage) {
    auto it = sim::g_view_source.find(d + o);
    if (it == sim::g_view_source.end() || it->second != src + o) return 0xD401;
  }
  const Result rc = sim::Update(d, size, sim::kFree, 0, 0, 0, sim::kNormal);
  if (rc == 0) for (u64 o = 0; o < size; o += sim::kPage) sim::g_view_source.erase(d + o);
  return rc;
}

#define memalign sim::Memalign
#define free sim::Free
#include "guest_memory_switch.cpp"
#undef memalign
#undef free

int main(int argc, char** argv) {
  using namespace sim;
  if (argc < 2) return std::printf("usage: %s SESSION.trace [pool]\n", argv[0]), 2;
  if (argc > 2) g_pool = std::atoi(argv[2]);
  void* heap = mmap(nullptr, kHeapSize, PROT_READ | PROT_WRITE,
                    MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
  g_heap = reinterpret_cast<u64>(heap);
  g_free[g_heap] = g_heap + kHeapSize;
  g_blocks[0] = {u64(1) << 48, kFree, 0, 0, 0};
  Update(g_heap, kHeapSize, kHeap, 3, 0, 0, 0);
  uint8_t* base = RexGmInit(0x120000000ull);

  // What the game must be able to reach, by page of the window: committed and not taken away.
  std::map<u64, int> want;
  FILE* f = std::fopen(argv[1], "r");
  if (!f) return std::perror(argv[1]), 2;
  double when, start = -1, next_line = 0;
  char op[4];
  size_t a, n, off;
  int x;
  u64 from = 0;
  size_t ops = 0, refused = 0;
  double first_refused = -1;
  const auto report = [&](double t) {
    std::printf("%7.0f s  %6zu blocks (peak %6zu)  %5zu page tables  %4zu MB committed  %4zu MB mapped  %zu refused\n", t,
                g_blocks.size(), g_peak, PageTables(), RexGmCommittedBytes() >> 20, RexGmMappedBytes() >> 20, refused);
  };
  const auto touch = [&](size_t at, size_t len) {
    for (size_t p = at & ~size_t(0xFFF); p < at + len; p += 0x1000) RexGmFaultIn(reinterpret_cast<u64>(base) + p);
  };
  while (std::fscanf(f, "%lf %3s %zx %zx %d %zx", &when, op, &a, &n, &x, &off) == 6) {
    if (start < 0) start = when, from = a;
    const size_t at = a - from;
    bool ok = true;
    if (op[0] == 'V') {
      RexGmAddView(base + at, off & ~size_t(0xFFF), n);
      continue;
    } else if (op[0] == 'C') {
      const RexGmAccess access = x == 0 ? REX_GM_NONE : x == 1 ? REX_GM_READ : REX_GM_WRITE;
      size_t o = 0;
      ok = RexGmWindowToOffset(reinterpret_cast<u64>(base) + at, &o) && RexGmCommit(o, n, access) &&
           RexGmProtect(base + at, n, access, nullptr);
      if (ok) {
        touch(at, n);
        // Physical memory is seen from the game's three windows on it and from the renderer's.
        if (o >= 0x100000000ull) {
          const size_t p = o - 0x100000000ull;
          for (size_t w : {size_t(0xA0000000), size_t(0xC0000000), size_t(0x100000000)}) touch(w + p, n);
        }
      }
      for (size_t p = at & ~size_t(0xFFF); p < at + n; p += 0x1000) want[p] = access == REX_GM_WRITE;
    } else if (op[0] == 'D' || op[0] == 'P') {
      const RexGmAccess access = op[0] == 'D' || x == 0 ? REX_GM_NONE : x == 1 ? REX_GM_READ : REX_GM_WRITE;
      ok = RexGmProtect(base + at, n, access, nullptr);
      if (ok && access == REX_GM_WRITE) touch(at, n);
      for (size_t p = at & ~size_t(0xFFF); p < at + n; p += 0x1000) {
        if (auto it = want.find(p); it != want.end()) it->second = access == REX_GM_WRITE;
      }
    }
    ++ops;
    if (!ok && ++refused && first_refused < 0) {
      first_refused = when - start;
      std::printf("first refused: %s %zx, %zx bytes\n", op, at, n);
      report(first_refused);
    }
    if (when - start >= next_line) report(when - start), next_line += 10;
  }
  report(when - start);

  // Every page the game committed is there; none it did not ask for can be reached.
  size_t missing = 0, extra = 0;
  if (!refused) {
    for (auto& [p, writable] : want) {
      const bool there = g_view_source.count(reinterpret_cast<u64>(base) + p);
      if (writable && !there) ++missing;
      if (!writable && there) ++extra;
    }
    for (auto& [addr, src] : g_view_source) {
      const u64 p = addr - reinterpret_cast<u64>(base);
      if (p < 0xA0000000 && !(p >= 0x7F000000 && p < 0x80000000) && !want.count(p)) ++extra;
      if (reinterpret_cast<u64>(RexGmShadowFor(addr)) != src) ++missing;
    }
  }
  const bool good = PageTables() <= kMaxTables && !refused && !missing && !extra;
  std::printf("%zu calls, peak %zu of %zu blocks, %zu page tables, heap peak %zu MB, %zu refused, %zu pages missing, %zu not "
              "asked for: %s\n", ops, g_peak, g_pool, PageTables(), g_heap_peak >> 20, refused, missing, extra, good ? "PASS" : "FAIL");
  return good ? 0 : 1;
}
