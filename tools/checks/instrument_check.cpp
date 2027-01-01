// Checks src/tbrb_instrument_reports.h: every button of every supported instrument, alone and in
// all combinations, against the formats' own tables; and that no report, whatever its bytes or
// length, reads past its end (build with -fsanitize=address,undefined).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>
#include "tbrb_instrument_reports.h"
using namespace tbrb::instruments;
static long bad = 0, done = 0;
static void Eq(const char* what, long got, long want) {
  ++done;
  if (got != want && ++bad <= 20) std::printf("FAIL %s: got %lx, want %lx\n", what, got, want);
}
int main() {
  Eq("id wired", int(Identify(0x1430, 0x4748, 0xFF, 0x5D, 1)), int(Kind::kXbox360Wired));
  Eq("id receiver", int(Identify(0x045E, 0x0719, 0xFF, 0x5D, 0x81)), int(Kind::kXbox360Wireless));
  Eq("id headset", int(Identify(0x045E, 0x0719, 0xFF, 0x5D, 0x82)), int(Kind::kNone));
  Eq("id wii rb", int(Identify(0x1BAD, 0x3010, 3, 0, 0)), int(Kind::kRbGuitarHid));
  Eq("id mouse", int(Identify(0x046D, 0xC077, 3, 1, 2)), int(Kind::kNone));
  // colours: green red yellow blue orange
  const uint16_t game[5] = {kXA, kXB, kXY, kXX, kXLb};
  const uint8_t gh[5] = {0x02, 0x04, 0x01, 0x08, 0x10}, rb[5] = {0x02, 0x04, 0x08, 0x01, 0x10};
  for (int m = 0; m < 32; ++m)
    for (int strum = 0; strum < 3; ++strum)
      for (int w = 0; w < 256; ++w) {
        uint16_t want = strum == 1 ? kXUp : strum == 2 ? kXDown : 0;
        for (int c = 0; c < 5; ++c) if (m >> c & 1) want |= game[c];
        // Xbox 360: wired, and the same report inside the receiver's
        for (uint8_t type : {kSubGuitar, kSubGuitarAlternate}) {
          uint8_t p[29] = {0, 1, 0, 0xF0, 0, 0x13};
          uint8_t* q = p + 4; q[0] = 0; q[1] = 0x14; q[2] = uint8_t(want); q[3] = uint8_t(want >> 8);
          const int16_t wv = int16_t(w * 257 - 32768); std::memcpy(q + 10, &wv, 2);
          State a, b; a.raw_type = b.raw_type = type;
          Parse(Kind::kXbox360Wired, q, 20, &a); Parse(Kind::kXbox360Wireless, p, 29, &b);
          Eq("360 wired", a.buttons, want); Eq("360 wireless", b.buttons, want);
          Eq("360 whammy", a.whammy, wv); Eq("360 type", b.sub_type, kSubGuitar);
        }
        uint8_t h[27] = {}; const uint8_t hat = strum == 1 ? 0 : strum == 2 ? 4 : 0x1F;
        for (int c = 0; c < 5; ++c) if (m >> c & 1) h[0] |= gh[c];
        h[2] = hat; h[5] = uint8_t(w); h[20] = 2;
        State g; Parse(Kind::kGhGuitarPs3, h, 27, &g);
        Eq("gh ps3", g.buttons, want); Eq("gh level", g.tilt, 0);
        if (w <= 0x80) Eq("gh whammy rest", g.whammy, -32768);
        if (w == 255) Eq("gh whammy full", g.whammy, 32767);
        h[0] = 0; for (int c = 0; c < 5; ++c) if (m >> c & 1) h[0] |= rb[c];
        h[2] = strum == 0 ? 8 : hat;
        State r; Parse(Kind::kRbGuitarHid, h, 27, &r);
        Eq("rb hid", r.buttons, want);
        if (w == 0 || w == 0x7F) Eq("rb whammy rest", r.whammy, -32768);
        if (w == 255) Eq("rb whammy full", r.whammy, 32767);
      }
  // Drums: pads by colour, cymbals, kick.
  const uint8_t dc[4] = {0x02, 0x04, 0x08, 0x01};
  for (int m = 0; m < 16; ++m) for (int kick = 0; kick < 2; ++kick) {
    uint16_t want = kick ? kXLb : 0; uint8_t p[27] = {}; p[2] = 8;
    for (int c = 0; c < 4; ++c) if (m >> c & 1) want |= game[c] | kXRightThumb, p[0] |= dc[c];
    if (kick) p[0] |= 0x10;
    if (m) p[1] |= 0x04;
    State s; Parse(Kind::kRbDrumsHid, p, 27, &s); Eq("rb drums hid", s.buttons, want);
    p[1] = 0; State g; Parse(Kind::kGhDrumsPs3, p, 27, &g); Eq("gh drums ps3", g.buttons, want);
    uint8_t q[20] = {0, 0x14, uint8_t(want), uint8_t(want >> 8)};
    State x; x.raw_type = kSubDrums; Parse(Kind::kXbox360Wired, q, 20, &x); Eq("rb drums 360", x.buttons, want);
    const uint16_t raw = uint16_t((want & ~kXRightThumb) | kXLeftThumb);
    uint8_t v[20] = {0, 0x14, uint8_t(raw), uint8_t(raw >> 8)};
    State y; y.raw_type = kSubDrums; Parse(Kind::kXbox360Wired, v, 20, &y); Eq("gh drums 360", y.buttons, want);
  }
  { uint8_t p[7] = {0x08, 0x08, 0}; State s; Parse(Kind::kRbDrumsHid, p, 7, &s);
    Eq("yellow cymbal", s.buttons, kXY | kXRightThumb);
    uint8_t o[7] = {0x20, 0, 8}; Parse(Kind::kGhDrumsPs3, o, 7, &s); Eq("orange cymbal", s.buttons, kXA | kXRightThumb); }
  // The receiver: joins, says its type, plays, leaves.
  { State s; uint8_t on[2] = {8, 0x80}, off[2] = {8, 0}, link[29] = {0, 0x0F, 0, 0xF0}; link[25] = 0x87;
    Parse(Kind::kXbox360Wireless, on, 2, &s); Eq("joined", s.present, 1);
    Parse(Kind::kXbox360Wireless, link, 29, &s); Eq("type", s.raw_type, 7);
    uint8_t p[29] = {0, 1, 0, 0xF0, 0, 0x14, 0x02, 0x10}; Parse(Kind::kXbox360Wireless, p, 29, &s);
    Eq("plays", s.buttons, kXA | kXDown);
    Parse(Kind::kXbox360Wireless, on, 2, &s); Eq("still playing", s.buttons, kXA | kXDown);
    Parse(Kind::kXbox360Wireless, off, 2, &s); Eq("left", s.present, 0); Eq("nothing held", s.buttons, 0); }
  { uint8_t c[] = {9,2,0x31,0,1,1,0,0xA0,0xFA, 9,4,0,0,2,0xFF,0x5D,1,0, 0x11,0x21,0,1,7,0x25,0x81,0x14,0,0,0,0,0x13,1,8,0,0};
    Eq("wired type", WiredSubType(c, sizeof(c)), 7);
    for (size_t n = 0; n < sizeof(c); ++n) { std::vector<uint8_t> v(c, c + n); Eq("cut descriptor", WiredSubType(v.data(), n), 0); } }
  std::srand(1);
  for (int i = 0; i < 400000; ++i) {
    const size_t n = size_t(std::rand() % 40); std::unique_ptr<uint8_t[]> d(new uint8_t[n ? n : 1]);
    for (size_t k = 0; k < n; ++k) d[k] = uint8_t(std::rand() >> 5);
    if (n && i % 2) d[0] = 0;
    State s; s.raw_type = uint8_t(6 + std::rand() % 4);
    Parse(Kind(1 + std::rand() % 6), d.get(), n, &s); ++done;
  }
  std::printf("instrument_check: %ld checks, %ld wrong\n", done, bad);
  return bad != 0;
}
