// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Cena 3D em resolução menor que a HUD (T16, tbrb_native_scene_scale). No Switch a GPU é o gargalo e o
// passe principal 720p com profundidade é o maior custo; a HUD vem depois, num passe sem profundidade
// no mesmo alvo de cor. O alvo 1280 usado COM profundidade passa a ser uma imagem escalada (ex. 960x540),
// e quando o mesmo alvo é usado sem profundidade (HUD) ou resolvido, um blit sobe a imagem escalada.
// Esta parte é só aritmética (tamanhos, scissor, região do blit), sem GPU.

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace tbrb::native::scene {

// O alvo de cor da cena e da HUD do GH3 (pitch do host, em pixels).
constexpr uint32_t kScenePitch = 1280;

// 1.0 (ou inválido: <= 0, NaN) = desligado; abaixo de 0.25 a cena ficaria ilegível.
inline float ClampScale(float s) {
  if (!(s > 0.0f)) return 1.0f;
  if (s >= 0.999f) return 1.0f;
  return std::max(s, 0.25f);
}
inline bool Enabled(float s) { return s < 1.0f; }

// Pixels da imagem escalada: arredonda para o mais próximo (meio sobe); nunca zera um tamanho não nulo.
inline uint32_t ScaledSize(float s, uint32_t px) {
  if (!px) return 0;
  return std::max(1u, uint32_t(std::floor(double(px) * double(s) + 0.5)));
}
inline uint32_t UnscaledSize(float s, uint32_t px) {
  if (!px) return 0;
  return uint32_t(std::floor(double(px) / double(s) + 0.5));
}

// Um intervalo [offset, offset + extent) do jogo em pixels escalados: o início desce e o fim sobe, para
// nenhum pixel que o jogo desenharia ficar de fora.
struct ScaledSpan {
  uint32_t offset, extent;
};
inline ScaledSpan ScaleSpan(float s, uint32_t offset, uint32_t extent) {
  if (!extent) return {uint32_t(std::floor(double(offset) * double(s))), 0};
  uint32_t begin = uint32_t(std::floor(double(offset) * double(s)));
  uint32_t end = uint32_t(std::ceil(double(offset + extent) * double(s)));
  return {begin, end - begin};
}

// Região trocada entre a imagem escalada e o alvo cheio. A cheia é cortada pelo menor dos dois; a
// escalada acompanha.
struct SceneBlit {
  bool valid;
  uint32_t full_w, full_h;      // região do alvo cheio
  uint32_t scaled_w, scaled_h;  // a mesma região na imagem escalada
};
inline SceneBlit BlitExtent(float s, uint32_t scaled_width, uint32_t scaled_height, uint32_t full_width,
                            uint32_t full_height) {
  uint32_t fw = std::min(full_width, UnscaledSize(s, scaled_width));
  uint32_t fh = std::min(full_height, UnscaledSize(s, scaled_height));
  uint32_t sw = std::min(scaled_width, ScaledSize(s, fw));
  uint32_t sh = std::min(scaled_height, ScaledSize(s, fh));
  if (!fw || !fh || !sw || !sh) return {false, 0, 0, 0, 0};
  return {true, fw, fh, sw, sh};
}

// Um draw vai para a imagem escalada se escreve o alvo 1280 de 1 amostra e testa/escreve profundidade.
// alias_msaa != 0 é a imagem de alias da T15 (outro alvo); msaa != 0 é MSAA de host.
inline bool Qualifies(uint32_t host_pitch, bool depth_used, uint32_t msaa, uint32_t alias_msaa) {
  return host_pitch == kScenePitch && depth_used && !msaa && !alias_msaa;
}


// Which draws of the 1280 target are the scene. The first rule (T16) put only the draws that use
// depth in the scaled image, and the ones without it (taken for the HUD) in the full one. The song
// list draws its sky and clouds without depth, between draws that use it, about 200 a frame: they
// stayed at full resolution, and the target went back and forth between the two images ten times
// a frame (measured on the PC build at 0.65: the song list took 40% more GPU time than at full
// resolution). In songs the 1280 target has only two clears with depth before the picture is put
// together, so scaling it bought nothing and cost two blits a frame.
//
// Here a draw belongs to the scene if it uses depth, or if it comes before the last draw with depth
// of the previous frame on this target (frames repeat their order; a wrong guess costs one blit or
// one blurrier draw for a frame). Scaling is active only when the previous frame had at least
// kMinSceneDraws scene draws on the target.
class ScenePhase {
 public:
  static constexpr uint32_t kMinSceneDraws = 16;
  // A draw on the 1280 target, in order. True when it belongs to the scene.
  bool Draw(bool depth_used) {
    const uint32_t ordinal = ordinal_++;
    if (depth_used) last_depth_ordinal_ = ordinal + 1;
    const bool scene = depth_used || ordinal < previous_last_depth_ordinal_;
    if (scene) ++scene_draws_;
    return scene;
  }
  bool Active() const { return previous_scene_draws_ >= kMinSceneDraws; }
  void EndFrame() {
    previous_last_depth_ordinal_ = last_depth_ordinal_;
    previous_scene_draws_ = scene_draws_;
    ordinal_ = last_depth_ordinal_ = scene_draws_ = 0;
  }
  uint32_t previous_scene_draws() const { return previous_scene_draws_; }
  uint32_t previous_last_depth_ordinal() const { return previous_last_depth_ordinal_; }
  uint32_t ordinal() const { return ordinal_; }

 private:
  uint32_t ordinal_ = 0, last_depth_ordinal_ = 0, scene_draws_ = 0;
  uint32_t previous_last_depth_ordinal_ = 0, previous_scene_draws_ = 0;
};

}  // namespace tbrb::native::scene
