// The window that shows shader precompilation (tbrb_precompile_shaders) before the game's first
// frame: how many of the saved shaders are ready, then that they all are.
//
// An ImGui dialog makes the presenter paint from the UI thread, which costs presented frames
// while it exists (the Linux port of this game, KI-14, and nfsmw-nx). So this one exists only from
// the start until the shaders are done (plus 3 s to read the result) and then deletes itself; it
// also gives up after 90 s if the renderer never reports anything.
#include <chrono>
#include <cstdio>

#include <imgui.h>

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/ui/imgui_dialog.h>

#include "native/tbrb_native_system.h"
#include "tbrb_ui_text.h"

REXCVAR_DECLARE(bool, tbrb_precompile_shaders);

namespace {

// In the game's language (tbrb_ui_text.h).
constexpr TbrbText kPrecompiling = {
    "Precompiling shaders before the game starts",
    "Précompilation des shaders avant le démarrage du jeu",
    "Shader werden vor dem Spielstart vorkompiliert",
    "Precompilando shaders antes de iniciar el juego",
    "Precompilazione degli shader prima dell'avvio del gioco"};
constexpr TbrbText kOfReady = {"%u of %u ready", "%u sur %u prêts", "%u von %u bereit",
                               "%u de %u listos", "%u di %u pronti"};
constexpr TbrbText kTurnOff = {
    "Turn this off in Settings > TBRB > Performance.",
    "Désactivable dans Settings > TBRB > Performance.",
    "Abschaltbar unter Settings > TBRB > Performance.",
    "Puedes desactivarlo en Settings > TBRB > Performance.",
    "Disattivabile in Settings > TBRB > Performance."};
constexpr TbrbText kReady = {"Shaders ready: %u in %.1f s", "Shaders prêts : %u en %.1f s",
                             "Shader bereit: %u in %.1f s", "Shaders listos: %u en %.1f s",
                             "Shader pronti: %u in %.1f s"};

class ShaderPrecompileDialog final : public rex::ui::ImGuiDialog {
 public:
  explicit ShaderPrecompileDialog(rex::ui::ImGuiDrawer* drawer)
      : rex::ui::ImGuiDialog(drawer), created_(std::chrono::steady_clock::now()) {}

  void OnDraw(ImGuiIO& io) override {
    const auto now = std::chrono::steady_clock::now();
    const tbrb::native::PrewarmProgress p = tbrb::native::GetPrewarmProgress();
    if (p.state == 3 || (p.state == 0 && now - created_ > std::chrono::seconds(90))) {
      Close();
      return;
    }
    if (p.state == 0) return;  // the saved list is still being read
    if (p.state == 2) {
      if (finished_ == std::chrono::steady_clock::time_point()) {
        finished_ = now;
        REXLOG_INFO("shader window: drawn as ready ({} in {} ms), closes in 3 s", p.done, p.ms);
      }
      if (now - finished_ > std::chrono::seconds(3)) {
        REXLOG_INFO("shader window: closed");
        Close();
        return;
      }
    }
    const ImVec2 center(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(520.0f, 0.0f), ImGuiCond_Always);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav |
                                   ImGuiWindowFlags_NoFocusOnAppearing;
    if (ImGui::Begin("Shaders###tbrb_shader_precompile", nullptr, flags)) {
      char line[160];
      if (p.state == 1) {
        ImGui::TextUnformatted(TbrbTr(kPrecompiling));
        std::snprintf(line, sizeof(line), TbrbTr(kOfReady), p.done, p.total);
        ImGui::TextUnformatted(line);
        ImGui::ProgressBar(p.total ? float(p.done) / float(p.total) : 0.0f, ImVec2(-1.0f, 0.0f));
        ImGui::TextUnformatted(TbrbTr(kTurnOff));
      } else {
        std::snprintf(line, sizeof(line), TbrbTr(kReady), p.done, p.ms / 1000.0);
        ImGui::TextUnformatted(line);
        ImGui::ProgressBar(1.0f, ImVec2(-1.0f, 0.0f));
      }
    }
    ImGui::End();
  }

 private:
  std::chrono::steady_clock::time_point created_;
  std::chrono::steady_clock::time_point finished_;
};

}  // namespace

void TbrbCreateShaderDialog(rex::ui::ImGuiDrawer* drawer) {
  if (!drawer || !REXCVAR_GET(tbrb_precompile_shaders) || !tbrb::native::Enabled()) return;
  new ShaderPrecompileDialog(drawer);  // deletes itself when closed
}
