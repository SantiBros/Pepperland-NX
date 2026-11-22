// switch_apm.h - the GPU mode the port asks the system for in handheld: Nintendo's own 460.8 MHz
// handheld configuration (apm 0x92220008, the one games may request), given back on exit.
//
// The port does not change the clocks itself. 0.0.12-0.0.24 had an automatic overclock (CPU 1785
// MHz and GPU 768 MHz kept through clkrst by a thread of its own); it was taken out in 0.0.25 at
// the player's request: clocks are for a clock tool (sys-clk, hoc-clk) to set, if the player wants.
//
// Portado de nfsmw-nx (sdk/src/ui/switch_apm.cpp). Fora do Switch tudo aqui é no-op. A configuração
// anterior é lida antes de trocar (apmGetPerformanceConfiguration) e restaurada em Restore(), em vez de
// fixar um valor "padrão" que pode variar entre firmwares.
#pragma once

#include <cstdint>

#include <rex/cvar.h>
#include <rex/logging.h>

#include "switch_apm_config.h"

#if defined(__SWITCH__)
#include <switch.h>
#endif

REXCVAR_DEFINE_BOOL(tbrb_switch_gpu_boost, true, "TBRB/Performance",
                    "GPU 460 MHz mode|In handheld, ask for the system's own 460.8 MHz GPU mode "
                    "(apm 0x92220008), one Nintendo lets games use: not an overclock. Docked the "
                    "system already gives 768 MHz. Left alone when a clock tool already runs the "
                    "GPU at 460.8 MHz or more")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

namespace tbrb::apm {

#if defined(__SWITCH__)
inline bool g_active = false;
inline ApmPerformanceMode g_mode = ApmPerformanceMode_Normal;
inline uint32_t g_previous = 0;

// The clock a module runs at now, 0 when it cannot be read.
inline uint32_t ReadClockHz(PcvModuleId module) {
  uint32_t hz = 0;
  if (R_FAILED(clkrstInitialize())) return 0;
  ClkrstSession session = {};
  if (R_SUCCEEDED(clkrstOpenSession(&session, module, 3))) {
    if (R_FAILED(clkrstGetClockRate(&session, &hz))) hz = 0;
    clkrstCloseSession(&session);
  }
  clkrstExit();
  return hz;
}

inline void Apply() {
  const uint32_t cpu_hz = ReadClockHz(PcvModuleId_CpuBus);
  // A GPU already at or above 460.8 MHz is an overclock tool's (sys-clk): changing the apm
  // configuration makes the system apply that configuration's clocks again. In 0.0.10 the GPU read
  // 768 MHz at start and 614.4 MHz for the whole session after the configurations were set.
  const uint32_t gpu_hz = ReadClockHz(PcvModuleId_GPU);
  REXLOG_INFO("clocks: CPU {:.1f} MHz, GPU {:.1f} MHz at start; the port does not change them",
              cpu_hz / 1e6, gpu_hz / 1e6);
  if (gpu_hz >= 459000000u) {
    REXLOG_INFO("apm performance configuration: GPU already {:.1f} MHz, left as is", gpu_hz / 1e6);
    return;
  }
  if (R_FAILED(apmInitialize())) {
    REXLOG_WARN("apm performance configuration: apmInitialize falhou");
    return;
  }
  // A configuração vale por modo: registra-se a do portátil (Normal) mesmo com o jogo aberto no dock, e o
  // sistema a aplica ao sair do dock. Pedir para o modo atual deixava o portátil a 307,2 MHz quando o jogo
  // abria no dock (2026-10-23).
  ApmPerformanceMode current = ApmPerformanceMode_Invalid;
  if (R_FAILED(apmGetPerformanceMode(&current))) current = ApmPerformanceMode_Invalid;
  const uint32_t want = ChooseConfiguration(Mode::Handheld, REXCVAR_GET(tbrb_switch_gpu_boost));
  if (!want) {
    REXLOG_INFO("apm performance configuration: sem alteração (boost desligado)");
    apmExit();
    return;
  }
  if (R_FAILED(apmGetPerformanceConfiguration(ApmPerformanceMode_Normal, &g_previous))) g_previous = 0;
  if (R_FAILED(apmSetPerformanceConfiguration(ApmPerformanceMode_Normal, want))) {
    REXLOG_WARN("apm performance configuration 0x{:08X}: recusada pelo sistema", want);
    apmExit();
    return;
  }
  g_mode = ApmPerformanceMode_Normal;
  g_active = true;
  REXLOG_INFO("apm performance configuration 0x{:08X} para o portátil (anterior 0x{:08X}, modo atual {})", want,
              g_previous, static_cast<int>(current));
}

inline void Restore() {
  if (!g_active) return;
  if (g_previous) apmSetPerformanceConfiguration(g_mode, g_previous);
  REXLOG_INFO("apm performance configuration 0x{:08X} restaurada", g_previous);
  apmExit();
  g_active = false;
}
#else
inline void Apply() {}
inline void Restore() {}
#endif

}  // namespace tbrb::apm
