// A stand-in for libnx's switch.h: enough for the SDK's guest_memory_switch.cpp to run on a PC over
// an emulated Horizon memory block table (see guest_memory_check.cpp).
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

typedef uint64_t u64;
typedef uint32_t u32;
typedef uint32_t Result;
typedef uint32_t Handle;
#define R_FAILED(r) ((r) != 0)
#define R_SUCCEEDED(r) ((r) == 0)
enum { Perm_None = 0, Perm_R = 1, Perm_W = 2, Perm_Rw = 3 };
struct VirtmemReservation { int unused; };

Handle envGetOwnProcessHandle();
void virtmemLock();
void virtmemUnlock();
void* virtmemFindAslr(size_t size, size_t guard);
void* virtmemFindCodeMemory(size_t size, size_t guard);
VirtmemReservation* virtmemAddReservation(void* mem, size_t size);
void virtmemRemoveReservation(VirtmemReservation* rv);
Result svcMapProcessCodeMemory(Handle, u64 dst, u64 src, u64 size);
Result svcUnmapProcessCodeMemory(Handle, u64 dst, u64 src, u64 size);
Result svcSetProcessMemoryPermission(Handle, u64 addr, u64 size, u32 perm);
Result svcMapProcessMemory(void* dst, Handle, u64 src, u64 size);
Result svcUnmapProcessMemory(void* dst, Handle, u64 src, u64 size);
