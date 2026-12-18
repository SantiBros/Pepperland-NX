// The debug menu (1.1.0): every setting of the port, in clear groups, with what the console is doing.
//
// Opened as the SDK's settings list was: hold L + R (or Minus + Plus) and press D-pad right (F4 on a
// PC). Up to 1.0.0 that opened the SDK's list of every setting by its folder (TBRB/Advanced,
// TBRB/Controls, ...). Now it opens this menu, laid out after the debug menus of the GTA IV and
// Prototype ports: tabs (Performance, Graphics, Audio, Controls, Game, Diagnostics, Advanced),
// live numbers at the top (frame rate, frame time, how much of the time the stage runs at the full
// rate, the console's clocks, memory), and each setting with its explanation under it. Nothing was
// taken away: a setting no tab names is shown under Advanced, and the last tab opens the SDK's own
// list of every setting (the SDK's too), as before.
//
// The player's options are in the game's own SETTINGS menu (tbrb_settings_menu.cpp); this menu is
// for testing and tuning. A change applies at once (or at the next start, as its row says); "Save to
// tbrb.toml" keeps the changes for the next time.
//
// An open ImGui window makes the presenter paint from the UI thread, which costs frames (see
// tbrb_shader_dialog.cpp): the menu exists only while it is open.
#include <algorithm>
#include <array>
#include <chrono>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/string.h>
#include <rex/ui/imgui_dialog.h>
#include <rex/ui/imgui_drawer.h>
#include <rex/ui/keybinds.h>
#include <rex/ui/overlay/debug_overlay.h>
#include <rex/ui/overlay/settings_overlay.h>

#ifdef __SWITCH__
#include <switch.h>
#endif

void TbrbWorldRateCounts(uint64_t* full, uint64_t* engine);
void TbrbInputCounts(uint64_t* polls, uint64_t* strums);
void TbrbBackCounts(uint64_t* menus, uint64_t* pause);
uint64_t TbrbDrumHits();
uint64_t TbrbGameFrames();
float TbrbEmulateFps();
bool TbrbInSong();
std::vector<std::string> TbrbDlcLines(std::vector<std::string>* skipped, std::string* folder);
std::vector<std::string> TbrbMicLines();
std::string TbrbDiscordState();
#ifdef __SWITCH__
extern "C" size_t RexGmCommittedBytes(void);
#endif

namespace {

#ifdef __SWITCH__
// The clock a module runs at now (clkrst), 0 when it cannot be read; as switch_apm.h does.
uint32_t ClockHz(PcvModuleId module) {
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
#endif

// The tabs and the settings each one shows, in this order. A TBRB setting no tab names goes to
// Advanced, so none is ever out of reach.
struct Tab {
  const char* title;
  const char* blurb;
  std::vector<const char*> names;
};

const std::vector<Tab>& Tabs() {
  static const std::vector<Tab> tabs = {
      {"Performance",
       "How fast the game runs. The port never changes the console's clocks: raise them with a "
       "clock tool if you want (see the README).",
       {"tbrb_full_rate_venue", "tbrb_full_rate_venue_late_ms", "tbrb_frame_vblanks_handheld",
        "tbrb_frame_vblanks_docked", "tbrb_switch_gpu_boost", "tbrb_native_scene_dynamic",
        "tbrb_native_scene_scale", "tbrb_precompile_shaders", "tbrb_native_async_pipelines",
        "tbrb_native_msaa_as_samples", "tbrb_native_gpu_profile"}},
      {"Graphics",
       "The picture: brightness, colour and sharpness, the 3D scene's size and its effects.",
       {"tbrb_display_gamma", "tbrb_display_saturation", "tbrb_display_sharpness",
        "tbrb_native_max_anisotropy", "tbrb_native_msaa", "tbrb_native_scene_upscale",
        "tbrb_native_scene_cas", "tbrb_native_scene_cas_sharpness", "tbrb_native_skip_bloom",
        "tbrb_native_skip_shadows", "tbrb_native_depth24", "tbrb_renderer"}},
      {"Audio", "The sound: volume, how the songs' audio is fed, and the microphone.",
       {"tbrb_volume", "tbrb_mic", "tbrb_audio_poll_60hz", "tbrb_audio_thread_priority",
        "tbrb_music_refill_after_mix", "tbrb_song_stream_catchup"}},
      {"Controls",
       "The buttons: layouts for guitar and drums, Auto Strum, HD Rumble, the prompts.",
       {"tbrb_instruments", "tbrb_controls", "tbrb_auto_strum", "tbrb_chord_window_ms",
        "tbrb_whammy", "tbrb_menu_back_b", "tbrb_drum_controls", "tbrb_switch_prompts",
        "tbrb_rumble", "tbrb_rumble_strength", "tbrb_map_green", "tbrb_map_red", "tbrb_map_yellow",
        "tbrb_map_blue", "tbrb_map_orange", "tbrb_map_overdrive", "tbrb_map_strum_up",
        "tbrb_map_strum_down", "input_xbox_layout"}},
      {"Game",
       "The game itself: language, name, menus, downloadable content, updates and Discord.",
       {"tbrb_language", "tbrb_player_name", "tbrb_dlc", "tbrb_dlc_folder", "tbrb_discord",
        "tbrb_discord_icon", "tbrb_update_check", "tbrb_settings_menu", "tbrb_offline_menus"}},
      {"Diagnostics", "What the port writes to its logs (logs/ next to tbrb.nro), and live counters.",
       {"tbrb_diagnostics", "tbrb_slow_frame_log_ms", "tbrb_stack_sampling",
        "tbrb_native_format_log", "tbrb_native_swap_log", "tbrb_native_rt_trace",
        "tbrb_native_texture_trace", "tbrb_native_texture_trace_addr",
        "tbrb_native_texture_trace_every", "tbrb_native_gpu_profile_every",
        "tbrb_native_gpu_profile_slow_ms"}},
      {"Advanced",
       "For testing only: settings that change how the port works inside. The defaults are the "
       "tested ones.",
       {}},
  };
  return tabs;
}

std::set<std::string> NamedSettings() {
  std::set<std::string> named;
  for (const Tab& t : Tabs()) {
    for (const char* n : t.names) named.insert(n);
  }
  return named;
}

rex::cvar::FlagEntry* Find(const std::string& name) {
  for (auto& e : rex::cvar::GetRegistry()) {
    if (e.name == name) return &e;
  }
  return nullptr;
}

// The game's colours: deep purple, warm cream text, orange for what is selected.
void PushStyle() {
  ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.12f, 0.06f, 0.13f, 0.94f));
  ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.95f, 0.52f, 0.11f, 0.85f));
  ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.96f, 0.92f, 0.82f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_TextDisabled, ImVec4(0.72f, 0.66f, 0.62f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_Tab, ImVec4(0.30f, 0.14f, 0.32f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_TabHovered, ImVec4(0.95f, 0.52f, 0.11f, 0.90f));
  ImGui::PushStyleColor(ImGuiCol_TabSelected, ImVec4(0.86f, 0.35f, 0.10f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.26f, 0.13f, 0.27f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.42f, 0.20f, 0.40f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(0.98f, 0.78f, 0.15f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.36f, 0.17f, 0.36f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.95f, 0.52f, 0.11f, 0.90f));
  ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.42f, 0.20f, 0.40f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.95f, 0.52f, 0.11f, 0.80f));
  ImGui::PushStyleColor(ImGuiCol_NavCursor, ImVec4(0.98f, 0.78f, 0.15f, 1.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 2.0f);
}
void PopStyle() {
  ImGui::PopStyleVar(3);
  ImGui::PopStyleColor(15);
}

const ImVec4 kAccent(0.98f, 0.78f, 0.15f, 1.0f);
const ImVec4 kGood(0.45f, 0.85f, 0.40f, 1.0f);
const ImVec4 kWarn(0.98f, 0.55f, 0.25f, 1.0f);

// One setting: its label in the colour of when it applies, its control, its explanation under it.
void Row(rex::cvar::FlagEntry& entry) {
  ImGui::PushID(entry.name.c_str());
  const bool read_only = entry.lifecycle == rex::cvar::Lifecycle::kInitOnly;
  if (read_only) ImGui::BeginDisabled();
  const size_t bar = entry.description.find('|');
  const std::string label = bar == std::string::npos ? entry.name : entry.description.substr(0, bar);
  const std::string explanation =
      bar == std::string::npos ? entry.description : entry.description.substr(bar + 1);
  const bool restart = entry.lifecycle == rex::cvar::Lifecycle::kRequiresRestart;
  ImGui::AlignTextToFramePadding();
  ImGui::TextUnformatted(label.c_str());
  if (restart) {
    ImGui::SameLine();
    ImGui::TextColored(kWarn, "(next start)");
  }
  const float control_x = std::max(ImGui::GetContentRegionAvail().x * 0.55f, 260.0f);
  ImGui::SameLine(control_x);
  ImGui::SetNextItemWidth(-1.0f);
  const std::string current = entry.getter();
  if (entry.type == rex::cvar::FlagType::Boolean) {
    bool v = rex::string::from_string<bool>(current, false);
    if (ImGui::Checkbox(v ? "On##v" : "Off##v", &v)) {
      rex::cvar::SetFlagByName(entry.name, v ? "true" : "false");
    }
  } else if (entry.type == rex::cvar::FlagType::String && !entry.constraints.allowed_values.empty()) {
    const auto& opts = entry.constraints.allowed_values;
    int cur = 0;
    for (int i = 0; i < int(opts.size()); ++i) {
      if (opts[i] == current) cur = i;
    }
    if (ImGui::BeginCombo("##v", opts[cur].c_str())) {
      for (int i = 0; i < int(opts.size()); ++i) {
        if (ImGui::Selectable(opts[i].c_str(), i == cur)) rex::cvar::SetFlagByName(entry.name, opts[i]);
        if (i == cur) ImGui::SetItemDefaultFocus();
      }
      ImGui::EndCombo();
    }
  } else if (entry.type == rex::cvar::FlagType::Int32 || entry.type == rex::cvar::FlagType::Int64 ||
             entry.type == rex::cvar::FlagType::Uint32 || entry.type == rex::cvar::FlagType::Uint64) {
    int v = std::atoi(current.c_str());
    const int lo = entry.constraints.min ? int(*entry.constraints.min) : INT_MIN;
    const int hi = entry.constraints.max ? int(*entry.constraints.max) : INT_MAX;
    if (ImGui::InputInt("##v", &v)) rex::cvar::SetFlagByName(entry.name, std::to_string(std::clamp(v, lo, hi)));
  } else if (entry.type == rex::cvar::FlagType::Double) {
    double v = std::atof(current.c_str());
    if (ImGui::InputDouble("##v", &v, 0.05, 0.1, "%.3f")) {
      if (entry.constraints.min) v = std::max(v, *entry.constraints.min);
      if (entry.constraints.max) v = std::min(v, *entry.constraints.max);
      rex::cvar::SetFlagByName(entry.name, std::to_string(v));
    }
  } else {
    char buf[256];
    rex::string::copy_truncating(buf, current, sizeof(buf));
    if (ImGui::InputText("##v", buf, sizeof(buf), ImGuiInputTextFlags_EnterReturnsTrue)) {
      rex::cvar::SetFlagByName(entry.name, buf);
    }
  }
  if (!explanation.empty()) {
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextDisabled("%s", explanation.c_str());
    ImGui::PopTextWrapPos();
  }
  ImGui::Spacing();
  if (read_only) ImGui::EndDisabled();
  ImGui::PopID();
}

class DebugMenu;
DebugMenu* g_menu = nullptr;
rex::ui::ImGuiDrawer* g_drawer = nullptr;
std::filesystem::path g_config_path;
std::unique_ptr<rex::ui::SettingsDialog> g_full_list;  // the SDK's list, from the last tab

class DebugMenu final : public rex::ui::ImGuiDialog {
 public:
  explicit DebugMenu(rex::ui::ImGuiDrawer* drawer) : rex::ui::ImGuiDialog(drawer) {
    REXLOG_INFO("debug menu: opened");
  }
  void RequestClose() { Close(); }

 protected:
  void OnClose() override {
    if (g_menu == this) g_menu = nullptr;
    REXLOG_INFO("debug menu: closed");
  }

  void OnDraw(ImGuiIO& io) override {
    Sample();
    const float w = std::min(io.DisplaySize.x * 0.86f, 980.0f);
    const float h = std::min(io.DisplaySize.y * 0.88f, 660.0f);
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always,
                            ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(w, h), ImGuiCond_Always);
    PushStyle();
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_NoTitleBar;
    if (ImGui::Begin("Pepperland NX debug menu###tbrb_debug_menu", nullptr, flags)) {
      if (!focused_) {
        ImGui::SetWindowFocus();
        focused_ = true;
      }
      Header();
      // L / R change the tab (the shortcut L + R + a D-pad direction never reaches the menu).
      int want = -1;
      const int count = int(Tabs().size()) + 1;
      if (ImGui::IsKeyPressed(ImGuiKey_GamepadL1, false)) want = (tab_ + count - 1) % count;
      if (ImGui::IsKeyPressed(ImGuiKey_GamepadR1, false)) want = (tab_ + 1) % count;
      if (ImGui::BeginTabBar("##tabs", ImGuiTabBarFlags_FittingPolicyScroll)) {
        for (int t = 0; t < count; ++t) {
          const char* title = t < count - 1 ? Tabs()[t].title : "All settings";
          const ImGuiTabItemFlags tf = want == t ? ImGuiTabItemFlags_SetSelected : 0;
          if (ImGui::BeginTabItem(title, nullptr, tf)) {
            tab_ = t;
            ImGui::BeginChild("##page", ImVec2(0, -ImGui::GetFrameHeightWithSpacing() * 1.4f), false);
            if (t < count - 1) {
              Page(t);
            } else {
              FullListPage();
            }
            ImGui::EndChild();
            ImGui::EndTabItem();
          }
        }
        ImGui::EndTabBar();
      }
      Footer();
      // B with nothing open, or +, closes the menu.
      // ImGui's "cancel" button: B (by letter, the SDK swaps ImGui's face buttons for it).
      const ImGuiKey cancel = io.ConfigNavSwapGamepadButtons ? ImGuiKey_GamepadFaceDown : ImGuiKey_GamepadFaceRight;
      const bool popup = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
      if (!popup && !ImGui::IsAnyItemActive() &&
          (ImGui::IsKeyPressed(cancel, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadStart, false) ||
           ImGui::IsKeyPressed(ImGuiKey_Escape, false))) {
        Close();
      }
    }
    ImGui::End();
    PopStyle();
  }

 private:
  // Live numbers, sampled about twice a second.
  void Sample() {
    const auto now = std::chrono::steady_clock::now();
    if (now - sampled_ < std::chrono::milliseconds(500)) return;
    sampled_ = now;
    // The game's frames (VdSwap), measured here: the debug overlay's sampler is not shared.
    const uint64_t frames = TbrbGameFrames();
    const double dt = std::chrono::duration<double>(now - frames_at_).count();
    if (frames_at_.time_since_epoch().count() && dt > 0) {
      stats_.fps = double(frames - last_frames_) / dt;
      stats_.frame_time_ms = stats_.fps > 0 ? 1000.0 / stats_.fps : 0.0;
    }
    stats_.frame_count = frames;
    last_frames_ = frames;
    frames_at_ = now;
    uint64_t full = 0, engine = 0;
    TbrbWorldRateCounts(&full, &engine);
    const uint64_t df = full - last_full_, de = engine - last_engine_;
    last_full_ = full;
    last_engine_ = engine;
    if (df + de) venue_share_ = double(df) / double(df + de);
    else if (!TbrbInSong()) venue_share_ = -1.0;
#ifdef __SWITCH__
    if (now - clocks_read_ > std::chrono::seconds(2)) {
      clocks_read_ = now;
      cpu_mhz_ = ClockHz(PcvModuleId_CpuBus) / 1e6;
      gpu_mhz_ = ClockHz(PcvModuleId_GPU) / 1e6;
      mem_mhz_ = ClockHz(PcvModuleId_EMC) / 1e6;
    }
    committed_mb_ = double(RexGmCommittedBytes()) / (1024.0 * 1024.0);
#endif
  }

  void Header() {
    ImGui::TextColored(kAccent, "PEPPERLAND NX");
    ImGui::SameLine();
#ifdef TBRB_VERSION_STRING
    ImGui::TextDisabled("debug menu  ·  %s", TBRB_VERSION_STRING);
#else
    ImGui::TextDisabled("debug menu");
#endif
    // The numbers strip.
    ImGui::Separator();
    ImGui::TextColored(stats_.fps >= 29.0 ? kGood : kWarn, "%.1f FPS", stats_.fps);
    ImGui::SameLine(0, 24);
    ImGui::Text("%.1f ms a frame", stats_.frame_time_ms);
    ImGui::SameLine(0, 24);
    if (venue_share_ < 0) {
      ImGui::TextDisabled("stage: menus");
    } else {
      ImGui::TextColored(venue_share_ > 0.9 ? kGood : kWarn, "stage at full rate %.0f%%", venue_share_ * 100.0);
    }
#ifdef __SWITCH__
    ImGui::SameLine(0, 24);
    ImGui::Text("CPU %.0f  GPU %.1f  memory %.0f MHz", cpu_mhz_, gpu_mhz_, mem_mhz_);
    ImGui::SameLine(0, 24);
    ImGui::Text("%.0f MB", committed_mb_);
#else
    ImGui::SameLine(0, 24);
    ImGui::TextDisabled("PC test build: no console clocks");
#endif
    ImGui::Separator();
  }

  void Page(int t) {
    const Tab& tab = Tabs()[size_t(t)];
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextDisabled("%s", tab.blurb);
    ImGui::PopTextWrapPos();
    ImGui::Spacing();
    if (std::string_view(tab.title) == "Performance") StatusMonitorSection();
    if (std::string_view(tab.title) == "Diagnostics") Counters();
    if (std::string_view(tab.title) == "Game") GameSection();
    if (std::string_view(tab.title) == "Audio") MicSection();
    std::vector<rex::cvar::FlagEntry*> rows;
    if (!tab.names.empty()) {
      for (const char* n : tab.names) {
        if (auto* e = Find(n)) rows.push_back(e);
      }
    } else {  // Advanced: every TBRB setting no tab names
      const auto named = NamedSettings();
      for (auto& e : rex::cvar::GetRegistry()) {
        if (e.category.rfind("TBRB/", 0) == 0 && !named.count(e.name)) rows.push_back(&e);
      }
      std::sort(rows.begin(), rows.end(), [](auto* a, auto* b) { return a->name < b->name; });
    }
    ImGui::SeparatorText("Settings");
    for (auto* e : rows) Row(*e);
  }

  void StatusMonitorSection() {
    ImGui::SeparatorText("FPS in Status Monitor");
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextDisabled(
        "Status Monitor Overlay (and its forks) shows the game's frame rate when SaltyNX is "
        "installed and \"FPS for console overlays\" below is on (it applies at the next start). "
        "The port then publishes its frame rate where the overlay reads it; it is off by default "
        "because it raises a limit every application shares until the console restarts.");
    ImGui::PopTextWrapPos();
    if (auto* e = Find("tbrb_saltynx")) Row(*e);
  }

  void MicSection() {
    ImGui::SeparatorText("Microphone");
    for (const std::string& line : TbrbMicLines()) ImGui::TextDisabled("%s", line.c_str());
  }

  void GameSection() {
    ImGui::SeparatorText("Downloadable content");
    std::vector<std::string> skipped;
    std::string folder;
    const auto found = TbrbDlcLines(&skipped, &folder);
    ImGui::TextDisabled("Folder: %s", folder.empty() ? "(not read: DLC off)" : folder.c_str());
    if (found.empty()) ImGui::TextDisabled("No packages loaded.");
    for (const std::string& line : found) {
      const size_t a = line.find('|'), b = line.rfind('|');
      ImGui::BulletText("%s  (%s MB)", line.substr(0, a).c_str(), line.substr(b + 1).c_str());
    }
    for (const std::string& s : skipped) ImGui::TextColored(kWarn, "skipped: %s", s.c_str());
    ImGui::SeparatorText("Discord");
    ImGui::TextDisabled("%s", TbrbDiscordState().c_str());
  }

  void Counters() {
    ImGui::SeparatorText("Live counters");
    uint64_t polls = 0, strums = 0, back_menu = 0, back_pause = 0;
    TbrbInputCounts(&polls, &strums);
    TbrbBackCounts(&back_menu, &back_pause);
    ImGui::Text("Pad reads %llu, auto strums %llu, drum hits %llu", (unsigned long long)polls,
                (unsigned long long)strums, (unsigned long long)TbrbDrumHits());
    ImGui::Text("B as back: %llu in menus, %llu in the pause menu", (unsigned long long)back_menu,
                (unsigned long long)back_pause);
    ImGui::Text("Game frames so far: %llu", (unsigned long long)stats_.frame_count);
  }

  void FullListPage() {
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextDisabled(
        "The SDK's own list of every setting, the port's and the SDK's, by folder (what this key "
        "opened up to 1.0.0). It opens in its own window; close it here.");
    ImGui::PopTextWrapPos();
    ImGui::Spacing();
    if (!g_full_list) {
      if (ImGui::Button("Open the full list of settings")) {
        g_full_list = std::make_unique<rex::ui::SettingsDialog>(g_drawer, g_config_path);
      }
    } else if (ImGui::Button("Close the full list of settings")) {
      g_full_list.reset();
    }
  }

  void Footer() {
    ImGui::Separator();
    if (ImGui::Button("Save to tbrb.toml")) {
      rex::cvar::SaveConfig(g_config_path);
      saved_ = std::chrono::steady_clock::now();
      REXLOG_INFO("debug menu: settings saved to {}", g_config_path.string());
    }
    ImGui::SameLine();
    if (std::chrono::steady_clock::now() - saved_ < std::chrono::seconds(3)) {
      ImGui::TextColored(kGood, "Saved.");
    } else {
      ImGui::TextDisabled("L / R: tab    A: choose    B: back, close    +: close");
    }
  }

  bool focused_ = false;
  int tab_ = 0;
  std::chrono::steady_clock::time_point sampled_{}, clocks_read_{}, saved_{}, frames_at_{};
  uint64_t last_frames_ = 0;
  rex::ui::FrameStats stats_{};
  uint64_t last_full_ = 0, last_engine_ = 0;
  double venue_share_ = -1.0;
  [[maybe_unused]] double cpu_mhz_ = 0, gpu_mhz_ = 0, mem_mhz_ = 0, committed_mb_ = 0;
};

void Toggle() {
  if (g_menu) {
    g_menu->RequestClose();  // deleted after its next draw (OnClose clears g_menu)
    g_full_list.reset();
    return;
  }
  g_menu = new DebugMenu(g_drawer);  // owns itself, as every ImGuiDialog
}

}  // namespace

// TbrbApp::OnCreateDialogs: the shortcut that opened the SDK's settings list opens this menu.
void TbrbDebugMenuInstall(rex::ui::ImGuiDrawer* drawer, const std::filesystem::path& config_path) {
  g_drawer = drawer;
  g_config_path = config_path;
  rex::ui::UnregisterBind("bind_settings");
  rex::ui::RegisterBind("bind_debug_menu", "F4", "Toggle Pepperland NX's debug menu", Toggle);
}
