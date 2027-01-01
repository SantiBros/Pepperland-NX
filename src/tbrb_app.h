// The Beatles: Rock Band (Xbox 360) for Nintendo Switch - application class.
//
// The game's PowerPC code is statically recompiled (generated/default/, never published) and runs on
// the ReXGlue SDK with the Horizon layer of project8-sw. Two renderers, chosen in tbrb.toml:
//   tbrb_renderer = "xenos"   the SDK's emulated Xbox 360 GPU on Vulkan (correct, slow on the Switch)
//   tbrb_renderer = "native"  the native Vulkan renderer of project8-sw / nfsmw-nx (src/native/)
#pragma once

#if !__has_include(<rex/crypto/sha256.h>)
#error "This port needs the patched SDK (ReXGlue v0.10.0 + the project8-sw series)."
#endif

#include <chrono>
#include <cstdio>
#include <memory>
#include <string>

#include <rex/logging.h>

#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/rex_app.h>
#include <rex/runtime.h>
#include <rex/system/gpu_plugin.h>
#include <rex/ui/overlay/achievement_notification.h>

#include "dump_gate.h"
#include "tbrb_cores.h"
#include "tbrb_update.h"
#include "frame_stats.h"
#include "native/tbrb_native_system.h"
#include "switch_apm.h"

// src/tbrb_input.cpp: parses tbrb_instruments and logs the result.
void TbrbLogInstrumentConfig();
// src/tbrb_diag.cpp: progress line every five seconds, list of files the game opens.
void TbrbDiagStart();
void TbrbSpinConfigure();
void TbrbDiagStop();
// src/tbrb_locale.cpp: the game's language and the player's name, before the game starts.
void TbrbApplyLocale(rex::Runtime* runtime);
// src/tbrb_dlc.cpp: the downloadable content packages in the dlc folder, for the game to find.
void TbrbDlcRegister(rex::Runtime* runtime);
// src/tbrb_discord.cpp: what Switch Discord Activity shows while the port runs.
void TbrbDiscordStart();
void TbrbDiscordStop();
void TbrbMicStop();
// src/tbrb_settings_menu.cpp: the Settings pop-up in the game's main menu, before the game starts.
void TbrbSettingsMenuInstall(rex::Runtime* runtime, const std::filesystem::path& config_path,
                             uint32_t image_base, uint32_t image_size);

#ifdef __SWITCH__
// SDK, src/core/guest_memory_switch.cpp (this port's patch): how guest memory is committed.
extern "C" int g_rex_gm_block_commit;
// SDK, src/ui/switch_crash_hooks.c: <NRO folder>/logs/rex/.
extern "C" const char* RexSwitchLogDir(void);
// SDK, src/ui/switch_saltynx.cpp: whether to publish FPS for SaltyNX's overlays.
extern "C" void RexSwitchSaltyNxHabilitar(int habilitado);
#endif

// Publishing the frame rate to Status Monitor-style overlays (through SaltyNX) means raising the
// session limit that every application on the console shares, which stays raised until a reboot,
// and briefly releasing the game's connection to the system's service manager once a minute while
// the overlay holds SaltyNX's only connection. Off by default since 0.0.21.
REXCVAR_DEFINE_BOOL(tbrb_saltynx, false, "TBRB/Advanced",
                    "FPS for console overlays (SaltyNX)|Publish the frame rate where Status Monitor "
                    "and similar overlays read it. Changes a limit shared by every application "
                    "until the console restarts")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DECLARE(std::string, tbrb_commit_blocks);
REXCVAR_DECLARE(bool, tbrb_stack_sampling);

void TbrbCreateShaderDialog(rex::ui::ImGuiDrawer* drawer);
// src/tbrb_debug_menu.cpp: the debug menu, on the shortcut that opened the SDK's settings list.
void TbrbDebugMenuInstall(rex::ui::ImGuiDrawer* drawer, const std::filesystem::path& config_path);
void TbrbDebugMenuFonts(ImFontAtlas* atlas);
// src/tbrb_rumble.cpp: ends HD Rumble's worker thread.
void TbrbRumbleStop();
void TbrbUsbInstrumentsStart();
void TbrbUsbInstrumentsStop();
void TbrbChartStop();

class TbrbApp : public rex::ReXApp {
 public:
  using rex::ReXApp::ReXApp;

  static std::unique_ptr<rex::ui::WindowedApp> Create(rex::ui::WindowedAppContext& ctx) {
    return std::unique_ptr<TbrbApp>(new TbrbApp(ctx, "tbrb", PPCImageConfig));
  }

  // The native renderer replaces the emulated GPU as a whole. With "xenos" the SDK creates the
  // emulated one itself: on the Switch the plugin is linked into the executable.
  void OnPreSetup(rex::RuntimeConfig& config) override {
    // Three or four cores (tbrb_cpu_cores), before the renderer and the game start their threads.
    TbrbCoresInit();
    if (tbrb::native::Enabled()) {
      config.graphics = tbrb::native::CreateGraphicsSystem();
    }
  }

  void OnPostSetup() override {
#ifdef TBRB_VERSION_STRING
    REXLOG_INFO("tbrb-nx {}", TBRB_VERSION_STRING);
#endif
#ifdef __SWITCH__
    // SaltyNX (the FPS line in Status Monitor-style overlays): off unless asked for, since reaching
    // its port changes a limit shared by every application on the console (src/ui/switch_saltynx.cpp).
    RexSwitchSaltyNxHabilitar(REXCVAR_GET(tbrb_saltynx) ? 1 : 0);
#endif
#if defined(TBRB_PC_TEST)
    // PC test only: the debug menu's "Save to tbrb.toml" (rex::cvar::SaveConfig) at start.
    if (std::getenv("TBRB_TEST_SAVE_CONFIG")) rex::cvar::SaveConfig(config_path());
#endif
    TbrbApplyLocale(runtime());
    TbrbDlcRegister(runtime());
    TbrbDiscordStart();
    TbrbLogInstrumentConfig();
    TbrbUsbInstrumentsStart();
    TbrbSpinConfigure();
    TbrbDiagStart();
    SetGuestFrameStats([this] { return SampleFrames(); });
    tbrb::apm::Apply();  // handheld GPU clock mode; no-op off the Switch
    // Updates from inside the game: a check at start, and the restart after an install.
    // It closes the window as the HOME menu's "close" does, so the game's, audio's and GPU's
    // threads stop before the process ends (quitting the loop alone leaves them running).
    TbrbUpdateStart([this] {
      app_context().CallInUIThread([this] {
        if (rex::ui::Window* w = window()) {
          w->RequestClose();
        } else {
          app_context().QuitFromUIThread();
        }
      });
    });
  }

  // The executable is loaded and its main thread not started yet: the Settings menu's changes to
  // the game's scripts and their checksums go in now.
  void OnPostLaunchModule(rex::system::XThread* thread) override {
#if defined(TBRB_PC_TEST)
    // PC test only: the loaded image, for reading its strings while developing.
    if (const char* dump = std::getenv("TBRB_TEST_DUMP_IMAGE")) {
      if (FILE* f = std::fopen(dump, "wb")) {
        const uint8_t* img = runtime()->memory()->TranslateVirtual<const uint8_t*>(
            uint32_t(PPCImageConfig.image_base));
        std::fwrite(img, 1, size_t(PPCImageConfig.image_size), f);
        std::fclose(f);
      }
    }
#endif
    (void)thread;
    TbrbSettingsMenuInstall(runtime(), config_path(), uint32_t(PPCImageConfig.image_base),
                            uint32_t(PPCImageConfig.image_size));
  }

  // The shader precompilation window (src/tbrb_shader_dialog.cpp).
  // The debug menu's fonts (the console's own font), in the menus' atlas.
  void OnConfigureFonts(ImFontAtlas* atlas) override { TbrbDebugMenuFonts(atlas); }

  void OnCreateDialogs(rex::ui::ImGuiDrawer* drawer) override {
    TbrbCreateShaderDialog(drawer);
    TbrbDebugMenuInstall(drawer, config_path());
  }

  // No achievement toast: a registered ImGui dialog makes the presenter paint from the UI thread,
  // which dropped guest frames in the Linux port of this game (its KI-14).
  std::unique_ptr<rex::ui::AchievementNotificationDialog> CreateAchievementNotificationDialog()
      override {
    return nullptr;
  }

  void OnShutdown() override {
    // The port's own worker threads end here: none is ever detached (libnx has no
    // pthread_detach; see tbrb_update.cpp).
    TbrbUpdateStop();
    TbrbDiscordStop();
    TbrbMicStop();
    TbrbRumbleStop();
    TbrbUsbInstrumentsStop();
    TbrbChartStop();
    TbrbDiagStop();
    tbrb::apm::Restore();
  }

  // The default.xex check: the last hook before the runtime exists, so refusing here leaves nothing
  // half-made. There is no setting to turn it off: the code in the NRO is that executable's.
  void OnConfigurePaths(rex::PathConfig& paths) override {
#ifdef __SWITCH__
    // hbloader passes no argv; the extracted disc is in game/ next to the NRO.
    if (paths.game_data_root.empty()) {
      paths.game_data_root = rex::filesystem::GetExecutableFolder() / "game";
    }
#endif
    dump_gate::Enforce(paths.game_data_root);
    TbrbUpdateConfigure(paths.game_data_root);
#ifdef __SWITCH__
    // Before the runtime creates the guest memory. "physical" is the default and the fix for the
    // kernel running out of memory blocks; the other two exist to compare on a console.
    const std::string blocks = REXCVAR_GET(tbrb_commit_blocks);
    g_rex_gm_block_commit = blocks == "off" ? 0 : blocks == "all" ? 2 : 1;
    // The SDK profiler pauses every thread of the game once per millisecond to sample its stack
    // when logs/rex/perfil_pilas.flag exists (it reads it 8 s after start). Left in place after a
    // test it slows every later run, so it is removed unless tbrb_stack_sampling asks for it.
    if (!REXCVAR_GET(tbrb_stack_sampling)) {
      const std::string flag = std::string(RexSwitchLogDir()) + "perfil_pilas.flag";
      if (std::remove(flag.c_str()) == 0) {
        REXLOG_INFO("removed {}: stack sampling slows the game (tbrb_stack_sampling = true keeps "
                    "it)", flag);
      }
    }
#endif
  }

 private:
  rex::ui::FrameStats SampleFrames() {
    const uint64_t total = tbrb::native::Enabled() ? tbrb::native::SwapsPresented() : 0;
    const double now_ms = std::chrono::duration<double, std::milli>(
                              std::chrono::steady_clock::now().time_since_epoch())
                              .count();
    const tbrb::frame_stats::Stats s = frame_sampler_.Sample(total, now_ms);
    return rex::ui::FrameStats{s.frame_time_ms, s.fps, s.frame_count};
  }

  tbrb::frame_stats::Sampler frame_sampler_;
};
