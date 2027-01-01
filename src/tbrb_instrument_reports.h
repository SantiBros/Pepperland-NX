// Real guitars and drum kits (1.2.0): the USB reports of the Guitar Hero and Rock Band instruments,
// decoded into what the game reads: an Xbox 360 guitar's or Rock Band drum kit's gamepad. Only the
// standard library, so tools/checks/instrument_check.cpp tests it alone.
//
// Formats: PlasticBand (github.com/TheNathannator/PlasticBand, documentation), Linux's xpad driver
// and SDL (the Xbox 360 receiver). No instrument was at hand: nothing here was checked on hardware.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace tbrb::instruments {

enum class Kind : uint8_t {
  kNone,
  kXbox360Wired,     // interface FF/5D/01
  kXbox360Wireless,  // the Xbox 360 receiver, interface FF/5D/81: one per controller
  kGhGuitarPs3,      // HID, also the World Tour PC guitar
  kRbGuitarHid,      // PS3 and Wii dongles
  kRbDrumsHid,       // PS3 and Wii
  kGhDrumsPs3,
};

inline const char* KindName(Kind k) {
  switch (k) {
    case Kind::kXbox360Wired: return "Xbox 360 (USB cable)";
    case Kind::kXbox360Wireless: return "Xbox 360 wireless receiver";
    case Kind::kGhGuitarPs3: return "Guitar Hero guitar (PS3)";
    case Kind::kRbGuitarHid: return "Rock Band guitar (PS3 or Wii)";
    case Kind::kRbDrumsHid: return "Rock Band drums (PS3 or Wii)";
    case Kind::kGhDrumsPs3: return "Guitar Hero drums (PS3)";
    case Kind::kNone: break;
  }
  return "none";
}

// The interface's class triple tells the Xbox 360 ones, the IDs the others.
inline Kind Identify(uint16_t vid, uint16_t pid, uint8_t cls, uint8_t sub, uint8_t proto) {
  if (cls == 0xFF && sub == 0x5D) {
    if (proto == 0x01) return Kind::kXbox360Wired;
    if (proto == 0x81) return Kind::kXbox360Wireless;
    return Kind::kNone;
  }
  if (cls != 0x03) return Kind::kNone;
  switch (uint32_t(vid) << 16 | pid) {
    case 0x12BA0100: case 0x1430474C: return Kind::kGhGuitarPs3;
    case 0x12BA0200: case 0x1BAD0004: case 0x1BAD3010: return Kind::kRbGuitarHid;
    case 0x12BA0210: case 0x1BAD0005: case 0x1BAD3110: return Kind::kRbDrumsHid;
    case 0x12BA0120: return Kind::kGhDrumsPs3;
  }
  return Kind::kNone;
}

constexpr uint8_t kSubGuitar = 0x06, kSubGuitarAlternate = 0x07, kSubDrums = 0x08, kSubBass = 0x0B;

// XInput buttons.
constexpr uint16_t kXUp = 0x0001, kXDown = 0x0002, kXLeft = 0x0004, kXRight = 0x0008, kXStart = 0x0010,
                   kXBack = 0x0020, kXLeftThumb = 0x0040, kXRightThumb = 0x0080, kXLb = 0x0100,
                   kXRb = 0x0200, kXGuide = 0x0400, kXA = 0x1000, kXB = 0x2000, kXX = 0x4000,
                   kXY = 0x8000;

struct State {
  bool present = false;
  uint8_t sub_type = 0;     // kSubGuitar or kSubDrums; 0: not an instrument (left alone)
  uint16_t buttons = 0;     // as the game reads them
  int16_t whammy = -32768;  // right X, resting at -32768
  int16_t tilt = 0;         // right Y
  uint8_t raw_type = 0;     // the Xbox 360 device's own subtype, once known
  bool gh_drums = false;    // an Xbox 360 Guitar Hero kit (it holds the left stick's click)
};

inline int16_t Le16(const uint8_t* p) { return int16_t(uint16_t(p[0] | p[1] << 8)); }

// Drum kits to the Rock Band 1 kit's hits: colour + right stick click, kick on LB. A cymbal (Rock
// Band 2/3 "pro" cymbals: the D-pad comes with it) is its colour's pad; a Guitar Hero kit's orange
// cymbal, with no lane of its own here, is green, the lane at the same end.
inline uint16_t Drums(uint16_t colours, bool kick, bool orange, uint16_t menu) {
  uint16_t b = uint16_t(menu | colours);
  if (orange) b |= kXA;
  if (b & (kXA | kXB | kXX | kXY)) b |= kXRightThumb;
  if (kick) b |= kXLb;
  return b;
}

// An Xbox 360 controller's configuration descriptor: after its first interface (FF/5D/01) comes a
// descriptor of type 0x21 whose fifth byte is the controller's type.
inline uint8_t WiredSubType(const uint8_t* d, size_t n) {
  bool ours = false;
  for (size_t at = 0; at + 2 <= n && d[at] >= 2 && at + d[at] <= n; at += d[at]) {
    if (d[at + 1] == 0x04 && d[at] >= 9) {
      ours = d[at + 5] == 0xFF && d[at + 6] == 0x5D && d[at + 7] == 0x01;
    } else if (ours && d[at + 1] == 0x21 && d[at] >= 5) {
      return d[at + 4] & 0x7F;
    }
  }
  return 0;
}

// The Xbox 360 controller's 20-byte report (00 14 ...).
inline bool Xbox360Pad(const uint8_t* d, size_t n, State* s) {
  if (n < 14 || d[0] != 0x00 || d[1] < 0x0E) return false;
  const uint16_t b = uint16_t(d[2] | d[3] << 8);
  s->present = true;
  if (s->raw_type == kSubDrums) {
    if (b & kXLeftThumb && !(b & kXRightThumb)) s->gh_drums = true;
    if (b & kXRightThumb) s->gh_drums = false;  // only a Rock Band kit flags its pads
    s->sub_type = kSubDrums;
    const uint16_t colours = b & (kXA | kXB | kXX | kXY);
    uint16_t menu = b & (kXUp | kXDown | kXLeft | kXRight | kXStart | kXBack | kXGuide);
    const bool cymbal = !s->gh_drums && (b & kXRb);
    if (cymbal) menu &= uint16_t(~(kXUp | kXDown));
    const bool second_kick = !s->gh_drums && (b & kXLeftThumb);
    // Face buttons pressed as buttons (menus) are left as they are, without the pad flag, on kits
    // that flag their pads.
    if (!s->gh_drums && !(b & (kXRightThumb | kXRb))) {
      s->buttons = uint16_t(menu | colours | ((b & kXLb) || second_kick ? kXLb : 0));
    } else {
      s->buttons = Drums(colours, (b & kXLb) || second_kick, s->gh_drums && (b & kXRb), menu);
    }
    s->whammy = 0;
    s->tilt = 0;
    return true;
  }
  if (s->raw_type == kSubGuitar || s->raw_type == kSubGuitarAlternate || s->raw_type == kSubBass) {
    s->sub_type = kSubGuitar;
    // Already what the game reads. The right bumper (the pedal's socket) is overdrive, as Back is.
    s->buttons = uint16_t(b & ~(kXRb | kXRightThumb));
    if (b & kXRb) s->buttons |= kXBack;
    s->whammy = Le16(d + 10);
    s->tilt = Le16(d + 12);
    return true;
  }
  s->sub_type = 0;  // a plain controller: not this module's
  s->buttons = 0;
  return true;
}

inline uint16_t Hat(uint8_t v) {
  switch (v & 0x0F) {
    case 0: return kXUp;
    case 1: return kXUp | kXRight;
    case 2: return kXRight;
    case 3: return kXDown | kXRight;
    case 4: return kXDown;
    case 5: return kXDown | kXLeft;
    case 6: return kXLeft;
    case 7: return kXUp | kXLeft;
  }
  return 0;  // 8, or 0x1F on Guitar Hero guitars
}

// One USB report. False when it says nothing about the instrument's state.
inline bool Parse(Kind kind, const uint8_t* d, size_t n, State* s) {
  if (kind == Kind::kXbox360Wired) return Xbox360Pad(d, n, s);
  if (kind == Kind::kXbox360Wireless) {
    if (n < 2) return false;
    if (d[0] & 0x08) {  // a controller joined or left this channel
      const uint8_t type = s->raw_type;
      const bool here = (d[1] & 0x80) != 0;
      if (!here || !s->present) *s = State{};
      if (here) s->raw_type = type;
      s->present = here;
      return true;
    }
    if (n >= 26 && d[0] == 0x00 && d[1] == 0x0F && d[2] == 0x00 && d[3] == 0xF0) {
      s->raw_type = d[25] & 0x7F;  // the link report: what kind of controller it is
      s->present = true;
      return true;
    }
    if (d[0] == 0x00 && d[1] == 0x01 && n >= 4 + 14) return Xbox360Pad(d + 4, n - 4, s);
    return false;
  }
  if (n < 7) return false;
  const uint8_t b0 = d[0], b1 = d[1];
  uint16_t menu = Hat(d[2]);
  if (b1 & 0x01) menu |= kXBack;
  if (b1 & 0x02) menu |= kXStart;
  if (b1 & 0x10) menu |= kXGuide;
  s->present = true;
  switch (kind) {
    case Kind::kGhGuitarPs3: {
      s->sub_type = kSubGuitar;
      uint16_t b = menu;
      if (b0 & 0x01) b |= kXY;  // yellow (the game's X_INPUT letters: yellow Y, blue X)
      if (b0 & 0x02) b |= kXA;
      if (b0 & 0x04) b |= kXB;
      if (b0 & 0x08) b |= kXX;
      if (b0 & 0x10) b |= kXLb;
      if (b0 & 0x20) b |= kXBack;  // the pedal
      s->buttons = b;
      // 0x80 at rest, 0xFF fully pressed.
      const int w = std::clamp(int(d[5]) - 0x80, 0, 0x7F);
      s->whammy = int16_t(-32768 + w * 65535 / 0x7F);
      s->tilt = 0;
      if (n >= 21) {  // accelerometer X: about 0x200 level, less when the neck points up
        const int x = int(d[19] | d[20] << 8) & 0x3FF;
        s->tilt = int16_t(std::clamp((0x200 - x) * 256, -32767, 32767));
      }
      return true;
    }
    case Kind::kRbGuitarHid: {
      s->sub_type = kSubGuitar;
      uint16_t b = menu;
      if (b0 & 0x01) b |= kXX;  // blue
      if (b0 & 0x02) b |= kXA;
      if (b0 & 0x04) b |= kXB;
      if (b0 & 0x08) b |= kXY;
      if (b0 & 0x10) b |= kXLb;
      if (b0 & 0x40) b |= kXLeftThumb;  // the solo frets' flag
      s->buttons = b;
      // 0 at rest, 0xFF pressed; 0x7F is "not moved for a while", wherever the bar is: at rest.
      s->whammy = d[5] == 0x7F || d[5] == 0x80 ? int16_t(-32768) : int16_t(-32768 + int(d[5]) * 257);
      s->tilt = (b0 & 0x20) ? 32767 : 0;
      return true;
    }
    case Kind::kRbDrumsHid: {
      s->sub_type = kSubDrums;
      uint16_t c = 0;
      if (b0 & 0x01) c |= kXX;
      if (b0 & 0x02) c |= kXA;
      if (b0 & 0x04) c |= kXB;
      if (b0 & 0x08) c |= kXY;
      const bool pad = b1 & 0x04, cymbal = b1 & 0x08, kick = (b0 & 0x30) != 0;
      if (cymbal) menu &= uint16_t(~(kXUp | kXDown));
      s->buttons = pad || cymbal ? Drums(c, kick, false, menu)
                                 : uint16_t(menu | c | (kick ? kXLb : 0));
      s->whammy = 0;
      return true;
    }
    case Kind::kGhDrumsPs3: {
      s->sub_type = kSubDrums;
      uint16_t c = 0;
      if (b0 & 0x01) c |= kXX;
      if (b0 & 0x02) c |= kXA;
      if (b0 & 0x04) c |= kXB;
      if (b0 & 0x08) c |= kXY;
      s->buttons = Drums(c, b0 & 0x10, b0 & 0x20, menu);
      s->whammy = 0;
      return true;
    }
    default: return false;
  }
}

}  // namespace tbrb::instruments
