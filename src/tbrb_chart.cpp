// A song's guitar and bass notes from its .mid (tbrb_chart.h).
#include "tbrb_chart.h"

#include <algorithm>
#include <map>

namespace tbrb::chart {
namespace {

struct Reader {
  const uint8_t* p;
  size_t size;
  size_t at = 0;
  bool ok = true;
  uint8_t U8() {
    if (at >= size) {
      ok = false;
      return 0;
    }
    return p[at++];
  }
  uint32_t U32() {
    uint32_t v = 0;
    for (int k = 0; k < 4; ++k) v = v << 8 | U8();
    return v;
  }
  uint16_t U16() { return uint16_t(U8() << 8 | U8()); }
  uint32_t Vlq() {
    uint32_t v = 0;
    for (int k = 0; k < 4; ++k) {
      const uint8_t c = U8();
      v = v << 7 | (c & 0x7F);
      if (!(c & 0x80)) return v;
    }
    ok = false;
    return v;
  }
};

struct Tempo {
  uint32_t tick;
  uint32_t usec_per_quarter;
};

// Milliseconds of a tick, with the tempo map (sorted by tick).
double TickMs(uint32_t tick, const std::vector<Tempo>& tempos, uint16_t division) {
  double ms = 0.0;
  uint32_t last_tick = 0;
  uint32_t usec = 500000;  // 120 BPM until the first tempo
  for (const Tempo& t : tempos) {
    if (t.tick >= tick) break;
    ms += double(t.tick - last_tick) * usec / division / 1000.0;
    last_tick = t.tick;
    usec = t.usec_per_quarter;
  }
  return ms + double(tick - last_tick) * usec / division / 1000.0;
}

}  // namespace

int DifficultyIndex(const std::string& symbol) {
  if (symbol == "easy") return 0;
  if (symbol == "medium") return 1;
  if (symbol == "hard") return 2;
  if (symbol == "expert") return 3;
  return -1;
}

bool Parse(const uint8_t* data, size_t size, const std::string& part, int difficulty,
           std::vector<Gem>* gems, std::string* error) {
  auto fail = [error](const std::string& why) {
    if (error) *error = why;
    return false;
  };
  gems->clear();
  if (difficulty < 0 || difficulty > 3) return fail("no such difficulty");
  std::string wanted = part == "bass" ? "PART BASS" : "PART GUITAR";
#if defined(TBRB_PC_TEST)
  if (part == "drum") wanted = "PART DRUMS";  // for the test player: kick, red, yellow, blue, green
#endif
  Reader r{data, size};
  if (r.U32() != 0x4D546864u) return fail("not a MIDI file");  // "MThd"
  const uint32_t header_size = r.U32();
  r.U16();  // format
  const uint16_t tracks = r.U16();
  const uint16_t division = r.U16();
  if (!r.ok || header_size < 6 || division == 0 || (division & 0x8000)) {
    return fail("unsupported MIDI header");
  }
  r.at = 8 + header_size;
  const int low = 60 + 12 * difficulty;  // green of this difficulty
  std::vector<Tempo> tempos;
  std::vector<std::pair<uint32_t, uint32_t>> note_ticks[5];  // (start, end) of each fret's notes
  bool found = false;
  for (uint16_t t = 0; t < tracks && r.ok; ++t) {
    if (r.U32() != 0x4D54726Bu) return fail("bad track");  // "MTrk"
    const uint32_t length = r.U32();
    const size_t end = r.at + length;
    if (!r.ok || end > size) return fail("track past the end of the file");
    uint32_t tick = 0;
    uint8_t running = 0;
    std::string name;
    struct Note {
      uint32_t on, off;
      int note;
    };
    std::vector<Note> notes;                 // this track's notes
    std::map<int, size_t> open;              // note number -> its note still sounding
    while (r.at < end && r.ok) {
      tick += r.Vlq();
      uint8_t status = r.U8();
      if (status == 0xFF) {
        const uint8_t type = r.U8();
        const uint32_t len = r.Vlq();
        if (r.at + len > end) return fail("meta event past the track");
        if (type == 0x03) name.assign(reinterpret_cast<const char*>(data + r.at), len);
        if (type == 0x51 && len == 3 && t == 0) {
          tempos.push_back({tick, uint32_t(data[r.at] << 16 | data[r.at + 1] << 8 | data[r.at + 2])});
        }
        r.at += len;
        continue;
      }
      if (status == 0xF0 || status == 0xF7) {
        r.at += r.Vlq();
        continue;
      }
      uint8_t first;
      if (status & 0x80) {
        running = status;
        first = r.U8();
      } else {
        if (!running) return fail("data without a status");
        first = status;
        status = running;
      }
      const uint8_t kind = status & 0xF0;
      const bool two = kind != 0xC0 && kind != 0xD0;
      const uint8_t second = two ? r.U8() : 0;
      if (kind == 0x90 && second > 0) {
        if (auto it = open.find(first); it != open.end()) notes[it->second].off = tick;
        open[first] = notes.size();
        notes.push_back({tick, tick, first});
      } else if (kind == 0x80 || kind == 0x90) {
        if (auto it = open.find(first); it != open.end()) {
          notes[it->second].off = tick;
          open.erase(it);
        }
      }
    }
    r.at = end;
    if (name == wanted) {
      found = true;
      for (const Note& n : notes) {
        if (n.note >= low && n.note < low + 5) note_ticks[n.note - low].push_back({n.on, n.off});
      }
    }
  }
  if (!found) return fail("no " + wanted + " track");
  std::sort(tempos.begin(), tempos.end(), [](const Tempo& a, const Tempo& b) { return a.tick < b.tick; });
  // Notes that start within a few ticks of each other are one chord (charts are quantized; this
  // only forgives a stray tick).
  std::map<uint32_t, std::pair<uint8_t, uint32_t>> by_tick;  // start -> (frets, latest end)
  for (int f = 0; f < 5; ++f) {
    for (const auto& [on, off] : note_ticks[f]) {
      auto& g = by_tick[on];
      g.first |= uint8_t(1u << f);
      g.second = std::max(g.second, off);
    }
  }
  const uint32_t together = std::max<uint32_t>(1, division / 48);  // 10 ticks at 480 a quarter
  uint32_t group_tick = 0, group_end = 0;
  for (const auto& [tick, g] : by_tick) {
    if (!gems->empty() && tick - group_tick <= together) {
      gems->back().frets |= g.first;
      group_end = std::max(group_end, g.second);
      gems->back().end_ms = int32_t(TickMs(group_end, tempos, division) + 0.5);
      continue;
    }
    group_tick = tick;
    group_end = std::max(tick, g.second);
    gems->push_back({int32_t(TickMs(tick, tempos, division) + 0.5), g.first,
                     int32_t(TickMs(group_end, tempos, division) + 0.5)});
  }
  if (gems->empty()) return fail("no notes at this difficulty");
  return true;
}

}  // namespace tbrb::chart
