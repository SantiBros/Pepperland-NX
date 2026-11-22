// SPDX-License-Identifier: GPL-3.0-or-later
//
// Native renderer for the Switch port: the app's own graphics system.
//
// Adapted from the native renderer of nfsmw-nx (StevensND/nfsmw-nx,
// app/src/nfsmw_nativo_sistema.h and .cpp, GPL-3.0), which draws Need for
// Speed: Most Wanted's frames with Vulkan instead of emulating the Xbox 360
// GPU. See docs/SWITCH_NATIVE_RENDERER.md.
//
// With tbrb_renderer = "native", the app's OnPreSetup puts this system in
// config.graphics and the SDK's Xenos emulation is not created. The game's
// Direct3D keeps running unchanged and fills its command ring; this system
// consumes the ring as the GPU would, answers everything the game waits for
// (registers, memory writes, interrupts, vblanks) and presents on each swap.

#pragma once

#include <cstdint>
#include <memory>

#include <rex/system/interfaces/graphics.h>

namespace tbrb::native {

// Whether the tbrb_renderer cvar asks for the native renderer.
bool Enabled();

// Swaps the native renderer has presented since startup (0 when disabled).
uint64_t SwapsPresented();

std::unique_ptr<rex::system::IGraphicsSystem> CreateGraphicsSystem();

// GPU progress the game can see: bumped whenever the command ring thread writes guest memory (a
// fence, a scratch register copy, the ring's read pointer). The game's Direct3D waits for the GPU by
// polling such values (src/tbrb_gpu_wait.cpp blocks on this instead of spinning).
uint64_t GpuProgress();
// Blocks until GpuProgress() != seen or the timeout passes. True if progress was seen.
bool WaitGpuProgress(uint64_t seen, uint32_t timeout_us);

// Shader precompilation before the game's first frame (tbrb_precompile_shaders), for the window
// that shows it. state: 0 not known yet, 1 preparing (done of total), 2 finished (total in ms),
// 3 nothing to prepare (no saved list yet, or the option is off).
struct PrewarmProgress {
  uint32_t state = 0;
  uint32_t done = 0;
  uint32_t total = 0;
  uint32_t ms = 0;
};
PrewarmProgress GetPrewarmProgress();

}  // namespace tbrb::native
