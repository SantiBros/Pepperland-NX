// Real Guitar Hero and Rock Band instruments over USB (1.2.0): the Xbox 360 ones with a cable or
// through the Xbox 360 wireless receiver, the PS3 ones and the Rock Band Wii ones through their own
// dongles. Handheld too, with a USB-C (OTG) adapter. (The Guitar Hero Wii ones are Bluetooth: they
// come in as a controller, see tbrb_real_instruments in tbrb_input.cpp and tools/missioncontrol.)
//
// One thread owns the USB side (libnx's usb:hs): once a second it takes any instrument nobody else
// has, and between that it waits on every open one's next report. tbrb_instrument_reports.h turns
// a report into the Xbox 360 guitar or drum kit the game was made for, and the input hook
// (tbrb_input.cpp) adds it to the player's own controller, which keeps working.
//
// PC test build: the reports come from the file TBRB_TEST_USB names, or from a player that strums
// the song's own chart (TBRB_TEST_USB_BOT), through the same decoder and the same hook.
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <fmt/format.h>

#include <rex/cvar.h>
#include <rex/logging.h>

#include "tbrb_cores.h"
#include "tbrb_instrument_reports.h"
#include "tbrb_usb_instruments.h"

#ifdef __SWITCH__
#include <malloc.h>
#include <switch.h>
#endif

REXCVAR_DEFINE_BOOL(tbrb_usb_instruments, true, "TBRB/Controls",
                    "USB instruments|Guitar Hero and Rock Band guitars and drums over USB: Xbox 360 "
                    "(cable or wireless receiver), PS3 and Rock Band Wii (their dongles)")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_UINT32(tbrb_usb_first_player, 1, "TBRB/Controls",
                      "USB instruments start at player|The first USB instrument plays for this "
                      "player, the next one for the next player")
    .range(1, 4);
REXCVAR_DECLARE(std::string, tbrb_instruments);

namespace {
using namespace tbrb::instruments;
constexpr int kMaxDevices = 8;

struct Device {
  bool used = false;
  Kind kind = Kind::kNone;
  uint16_t vid = 0, pid = 0;
  State state;
  bool logged = false;
  uint64_t order = 0;
};
std::mutex g_mutex;
std::array<Device, kMaxDevices> g_devices;  // under g_mutex
uint64_t g_order = 0;
std::atomic<int> g_playing{0};  // instruments present: 0 costs the input hook one atomic read
std::atomic<uint64_t> g_reports{0};

void Recount() {
  int n = 0;
  for (const Device& d : g_devices) n += d.used && d.state.present && d.state.sub_type;
  g_playing.store(n, std::memory_order_release);
}

void Feed(int index, const uint8_t* data, size_t size) {
  std::lock_guard<std::mutex> lock(g_mutex);
  Device& d = g_devices[size_t(index)];
  if (!d.used) return;
  const uint8_t was = d.state.present ? d.state.sub_type : 0;
  // A receiver that did not say what is on it (it was connected before the game started): the
  // instrument the player chose.
  if (d.kind == Kind::kXbox360Wireless && !d.state.raw_type && size > 1 && data[0] == 0 &&
      data[1] == 1) {
    d.state.raw_type =
        REXCVAR_GET(tbrb_instruments).find("drums") != std::string::npos ? kSubDrums : kSubGuitar;
  }
  Parse(d.kind, data, size, &d.state);
  g_reports.fetch_add(1, std::memory_order_relaxed);
  const uint8_t now = d.state.present ? d.state.sub_type : 0;
  if (now != was || !d.logged) {
    d.logged = true;
    if (now && !was) d.order = ++g_order;
    REXLOG_INFO("USB instrument: {} {:04X}:{:04X}: {}", KindName(d.kind), d.vid, d.pid,
                !d.state.present ? "nothing on it"
                : now == kSubDrums ? "drums"
                : now              ? "guitar"
                                   : "not a guitar or drums, left alone");
    Recount();
  }
}

int Open(Kind kind, uint16_t vid, uint16_t pid) {
  std::lock_guard<std::mutex> lock(g_mutex);
  for (int i = 0; i < kMaxDevices; ++i) {
    if (g_devices[size_t(i)].used) continue;
    g_devices[size_t(i)] = Device{};
    g_devices[size_t(i)].used = true;
    g_devices[size_t(i)].kind = kind;
    g_devices[size_t(i)].vid = vid;
    g_devices[size_t(i)].pid = pid;
    return i;
  }
  return -1;
}

void Close(int index) {
  std::lock_guard<std::mutex> lock(g_mutex);
  g_devices[size_t(index)] = Device{};
  Recount();
}

std::thread g_thread;
std::atomic<bool> g_stop{false};

#ifdef __SWITCH__
constexpr size_t kPage = 0x1000;

struct UsbDevice {
  bool open = false;
  int index = -1;
  Kind kind = Kind::kNone;
  UsbHsClientIfSession session{};
  UsbHsClientEpSession in{}, out{};
  bool has_out = false;
  uint8_t* buffer = nullptr;  // two pages: reports in, commands out
  uint32_t size = 0;
};
UsbDevice g_usb[kMaxDevices];

bool Post(UsbDevice& u) {
  uint32_t id = 0;
  return R_SUCCEEDED(usbHsEpPostBufferAsync(&u.in, u.buffer, u.size, 0, &id));
}

void Send(UsbDevice& u, const uint8_t (&command)[12]) {
  if (!u.has_out) return;
  std::memcpy(u.buffer + kPage, command, sizeof(command));
  uint32_t id = 0;
  // Not waited for: a receiver that does not take it must not hold the thread.
  if (R_SUCCEEDED(usbHsEpPostBufferAsync(&u.out, u.buffer + kPage, sizeof(command), 0, &id)) &&
      R_SUCCEEDED(eventWait(&u.out.eventXfer, 100'000'000ull))) {
    eventClear(&u.out.eventXfer);
    UsbHsXferReport report[1];
    uint32_t count = 0;
    usbHsEpGetXferReport(&u.out, report, 1, &count);
  }
}

void Release(UsbDevice& u) {
  if (!u.open) return;
  if (u.has_out) usbHsEpClose(&u.out);
  usbHsEpClose(&u.in);
  usbHsIfClose(&u.session);
  std::free(u.buffer);
  Close(u.index);
  REXLOG_INFO("USB instrument: {} unplugged", KindName(u.kind));
  u = UsbDevice{};
}

// An Xbox 360 controller on a cable says what it is in its configuration descriptor.
uint8_t WiredType(UsbDevice& u) {
  uint32_t got = 0;
  std::memset(u.buffer, 0, kPage);
  if (R_FAILED(usbHsIfCtrlXfer(&u.session, 0x80, 0x06, 0x0200, 0, 0x200, u.buffer, &got))) return 0;
  return WiredSubType(u.buffer, std::min<size_t>(got, 0x200));
}

void Take(const UsbHsInterface& inf, Kind kind) {
  UsbDevice* u = nullptr;
  for (UsbDevice& d : g_usb) {
    if (!d.open) { u = &d; break; }
  }
  if (!u) return;
  UsbHsInterface copy = inf;
  Result rc = usbHsAcquireUsbIf(&u->session, &copy);
  if (R_FAILED(rc)) return;  // another program has it (sys-con, for one)
  const UsbHsInterfaceInfo& info = u->session.inf.inf;
  usb_endpoint_descriptor in{}, out{};
  for (int i = 0; i < 15; ++i) {
    const auto& e = info.input_endpoint_descs[i];
    if (!in.bLength && e.bLength && (e.bmAttributes & 3) == 3) in = e;
    const auto& o = info.output_endpoint_descs[i];
    if (!out.bLength && o.bLength && (o.bmAttributes & 3) == 3) out = o;
  }
  const uint32_t size = std::min<uint32_t>(in.wMaxPacketSize & 0x7FF, 512);
  u->buffer = static_cast<uint8_t*>(memalign(kPage, 2 * kPage));
  if (!size || !u->buffer || R_FAILED(rc = usbHsIfOpenUsbEp(&u->session, &u->in, 1, size, &in))) {
    REXLOG_WARN("USB instrument: {} could not be opened ({:#x})", KindName(kind), rc);
    std::free(u->buffer);
    usbHsIfClose(&u->session);
    *u = UsbDevice{};
    return;
  }
  u->size = size;
  u->kind = kind;
  u->has_out = out.bLength && R_SUCCEEDED(usbHsIfOpenUsbEp(&u->session, &u->out, 1,
                                                          out.wMaxPacketSize & 0x7FF, &out));
  u->index = Open(kind, inf.device_desc.idVendor, inf.device_desc.idProduct);
  u->open = true;
  if (kind == Kind::kXbox360Wired) {
    const uint8_t type = WiredType(*u);
    std::lock_guard<std::mutex> lock(g_mutex);
    g_devices[size_t(u->index)].state.raw_type = type;
    REXLOG_INFO("USB instrument: Xbox 360 controller type {:#x}", type);
  }
  if (!Post(*u)) {
    Release(*u);
    return;
  }
  if (kind == Kind::kXbox360Wireless) {
    Send(*u, {0x08, 0x00, 0x0F, 0xC0});  // who is there
    // The light of the first free player, steady: without it the instrument keeps searching.
    Send(*u, {0x00, 0x00, 0x08, uint8_t(0x46 + (u->index & 3))});
  }
  REXLOG_INFO("USB instrument: {} {:04X}:{:04X} plugged in", KindName(kind),
              inf.device_desc.idVendor, inf.device_desc.idProduct);
}

void Look() {
  static std::vector<UsbHsInterface> list(16);
  UsbHsInterfaceFilter filters[5] = {};
  for (int i = 0; i < 2; ++i) {
    filters[i].Flags = UsbHsInterfaceFilterFlags_bInterfaceClass |
                       UsbHsInterfaceFilterFlags_bInterfaceSubClass |
                       UsbHsInterfaceFilterFlags_bInterfaceProtocol;
    filters[i].bInterfaceClass = 0xFF;
    filters[i].bInterfaceSubClass = 0x5D;
    filters[i].bInterfaceProtocol = i ? 0x81 : 0x01;
  }
  const uint16_t vendors[3] = {0x12BA, 0x1BAD, 0x1430};
  for (int i = 0; i < 3; ++i) {
    filters[2 + i].Flags = UsbHsInterfaceFilterFlags_idVendor | UsbHsInterfaceFilterFlags_bInterfaceClass;
    filters[2 + i].idVendor = vendors[i];
    filters[2 + i].bInterfaceClass = 0x03;
  }
  for (const auto& f : filters) {
    s32 n = 0;
    if (R_FAILED(usbHsQueryAvailableInterfaces(&f, list.data(), list.size() * sizeof(list[0]), &n))) continue;
    for (s32 i = 0; i < n && i < s32(list.size()); ++i) {
      const auto& d = list[size_t(i)];
      const Kind kind = Identify(d.device_desc.idVendor, d.device_desc.idProduct,
                                 d.inf.interface_desc.bInterfaceClass,
                                 d.inf.interface_desc.bInterfaceSubClass,
                                 d.inf.interface_desc.bInterfaceProtocol);
      if (kind != Kind::kNone) Take(d, kind);
    }
  }
}

void Main() {
  TbrbPreferCore3("USB instruments");
  Result rc = usbHsInitialize();
  if (R_FAILED(rc)) {
    REXLOG_WARN("USB instruments: no USB host service ({:#x})", rc);
    return;
  }
  REXLOG_INFO("USB instruments: looking for guitars and drums");
  uint64_t looked = 0;
  while (!g_stop.load(std::memory_order_acquire)) {
    const uint64_t now = armTicksToNs(armGetSystemTick());
    if (!looked || now - looked > 1'000'000'000ull) {
      looked = now;
      Look();
    }
    Waiter waiters[kMaxDevices];
    UsbDevice* who[kMaxDevices];
    s32 n = 0;
    for (UsbDevice& u : g_usb) {
      if (u.open) who[n] = &u, waiters[n++] = waiterForEvent(&u.in.eventXfer);
    }
    if (!n) {
      svcSleepThread(200'000'000);
      continue;
    }
    s32 signaled = -1;
    if (R_FAILED(waitObjects(&signaled, waiters, n, 200'000'000ull)) || signaled < 0) continue;
    UsbDevice& u = *who[signaled];
    eventClear(&u.in.eventXfer);
    UsbHsXferReport report[1];
    uint32_t count = 0;
    if (R_FAILED(usbHsEpGetXferReport(&u.in, report, 1, &count)) ||
        (count && R_FAILED(report[0].res))) {
      Release(u);
      continue;
    }
    if (!count) continue;
    Feed(u.index, u.buffer, report[0].transferredSize);
    if (!Post(u)) Release(u);
  }
  for (UsbDevice& u : g_usb) Release(u);
  usbHsExit();
}

#elif defined(TBRB_PC_TEST)
// Lines of the file: "KEY VID PID CLASS SUBCLASS PROTOCOL HEXBYTES" (KEY: which plug). A new KEY
// is plugged in, one that is gone was unplugged.
void Main() {
  const char* path = std::getenv("TBRB_TEST_USB");
  if (!path) return;
  std::array<std::string, kMaxDevices> keys, last;
  std::array<int, kMaxDevices> index;
  index.fill(-1);
  while (!g_stop.load()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(4));
    std::ifstream f(path);
    std::array<bool, kMaxDevices> seen{};
    std::string line;
    while (std::getline(f, line)) {
      std::istringstream in(line);
      std::string key, hex;
      unsigned v = 0, p = 0, c = 0, s = 0, r = 0;
      if (!(in >> key >> std::hex >> v >> p >> c >> s >> r >> hex)) continue;
      int k = -1;
      for (int i = 0; i < kMaxDevices; ++i) if (keys[size_t(i)] == key) k = i;
      const Kind kind = Identify(uint16_t(v), uint16_t(p), uint8_t(c), uint8_t(s), uint8_t(r));
      if (k < 0 && kind != Kind::kNone) {
        for (int i = 0; i < kMaxDevices && k < 0; ++i) if (keys[size_t(i)].empty()) k = i;
        if (k < 0) continue;
        keys[size_t(k)] = key;
        index[size_t(k)] = Open(kind, uint16_t(v), uint16_t(p));
      }
      if (k < 0) continue;
      seen[size_t(k)] = true;
      if (last[size_t(k)] == hex) continue;
      last[size_t(k)] = hex;
      std::vector<uint8_t> b;
      for (size_t i = 0; i + 1 < hex.size(); i += 2) b.push_back(uint8_t(std::stoul(hex.substr(i, 2), nullptr, 16)));
      if (kind == Kind::kXbox360Wired && b.size() > 1 && b[1] == 0x02) {  // its descriptor
        std::lock_guard<std::mutex> lock(g_mutex);
        g_devices[size_t(index[size_t(k)])].state.raw_type = WiredSubType(b.data(), b.size());
        continue;
      }
      Feed(index[size_t(k)], b.data(), b.size());
    }
    for (size_t i = 0; i < kMaxDevices; ++i) {
      if (keys[i].empty() || seen[i]) continue;
      Close(index[i]);
      keys[i].clear();
      last[i].clear();
    }
  }
}
#else
void Main() {}
#endif
}  // namespace

#if defined(TBRB_PC_TEST)
// The player that reads the chart (tbrb_song_chart.cpp): frets and strum for the song's time now.
bool TbrbChartTestPlayer(int pad, uint32_t* frets, bool* strum);

// A raw report of the instrument TBRB_TEST_USB_BOT names, for what that player holds now.
void TestBot() {
  static const char* bot = std::getenv("TBRB_TEST_USB_BOT");
  if (!bot) return;
  static int device = -1;
  static const std::string kind = bot;
  if (kind == "wii" || kind == "wiidrums" || kind == "pad") return;  // through the controller
  uint32_t f = 0;  // green 1, red 2, yellow 4, blue 8, orange 16; drums: kick, red, yellow, blue, green
  bool strum = false;
  TbrbChartTestPlayer(int(REXCVAR_GET(tbrb_usb_first_player)) - 1, &f, &strum);
  uint8_t r[29] = {};
  size_t n = 27;
  auto bit = [&](int c, uint8_t b) { return uint8_t(f >> c & 1 ? b : 0); };
  if (kind == "360w" || kind == "360") {
    if (device < 0) {
      device = kind == "360w" ? Open(Kind::kXbox360Wireless, 0x045E, 0x0719) : Open(Kind::kXbox360Wired, 0x1430, 0x4748);
      if (kind == "360w") {
        uint8_t link[29] = {0, 0x0F, 0, 0xF0};
        link[25] = kSubGuitarAlternate;
        Feed(device, link, 29);
      } else {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_devices[size_t(device)].state.raw_type = kSubGuitar;
      }
    }
    uint8_t* q = r;
    n = 20;
    if (kind == "360w") r[1] = 1, r[3] = 0xF0, q = r + 4, n = 29;
    q[1] = kind == "360w" ? 0x13 : 0x14;
    q[2] = strum ? 0x02 : 0;
    q[3] = uint8_t(bit(4, 0x01) | bit(0, 0x10) | bit(1, 0x20) | bit(3, 0x40) | bit(2, 0x80));
    q[11] = 0x80;
  } else if (kind == "ghps3") {
    if (device < 0) device = Open(Kind::kGhGuitarPs3, 0x12BA, 0x0100);
    r[0] = uint8_t(bit(0, 2) | bit(1, 4) | bit(2, 1) | bit(3, 8) | bit(4, 16));
    r[2] = strum ? 4 : 0x1F;
    r[5] = 0x80;
    r[20] = 2;
  } else if (kind == "360drums") {  // a wired Rock Band kit, its pads flagged by the right stick's click
    if (device < 0) {
      device = Open(Kind::kXbox360Wired, 0x1BAD, 0x0003);
      std::lock_guard<std::mutex> lock(g_mutex);
      g_devices[size_t(device)].state.raw_type = kSubDrums;
    }
    if (!strum) f = 0;
    n = 20;
    r[1] = 0x14;
    r[2] = f & 0x1E ? 0x80 : 0;
    r[3] = uint8_t(bit(0, 0x01) | bit(1, 0x20) | bit(2, 0x80) | bit(3, 0x40) | bit(4, 0x10));
  } else if (kind == "rbdrums") {  // PS3 or Wii dongle
    if (device < 0) device = Open(Kind::kRbDrumsHid, 0x1BAD, 0x0005);
    if (!strum) f = 0;
    r[0] = uint8_t(bit(0, 16) | bit(1, 4) | bit(2, 8) | bit(3, 1) | bit(4, 2));
    r[1] = f & 0x1E ? 4 : 0;
    r[2] = 8;
  } else if (kind == "ghdrums") {  // Guitar Hero kit, PS3; green as its orange cymbal
    if (device < 0) device = Open(Kind::kGhDrumsPs3, 0x12BA, 0x0120);
    if (!strum) f = 0;
    r[0] = uint8_t(bit(0, 16) | bit(1, 4) | bit(2, 8) | bit(3, 1) | bit(4, 32));
    r[2] = 8;
  } else {
    if (device < 0) device = Open(Kind::kRbGuitarHid, 0x1BAD, 0x3010);
    r[0] = uint8_t(bit(0, 2) | bit(1, 4) | bit(2, 8) | bit(3, 1) | bit(4, 16));
    r[2] = strum ? 4 : 8;
    r[5] = 0x7F;
  }
  Feed(device, r, n);
}
#endif

void TbrbUsbInstrumentsStart() {
  if (!REXCVAR_GET(tbrb_usb_instruments) || g_thread.joinable()) return;
  g_stop = false;
  try {
    g_thread = std::thread(Main);  // joined by TbrbUsbInstrumentsStop, never detached
  } catch (const std::system_error&) {
    REXLOG_WARN("USB instruments: no thread for them");
  }
}

void TbrbUsbInstrumentsStop() {
  g_stop.store(true, std::memory_order_release);
  if (g_thread.joinable()) g_thread.join();
}

bool TbrbUsbInstrument(uint32_t slot, State* out) {
#if defined(TBRB_PC_TEST)
  if (slot == 0) TestBot();
#endif
  if (!g_playing.load(std::memory_order_acquire)) return false;
  const uint32_t first = REXCVAR_GET(tbrb_usb_first_player) - 1;
  if (slot < first) return false;
  uint32_t nth = slot - first;
  std::lock_guard<std::mutex> lock(g_mutex);
  // In the order they came.
  uint64_t after = 0;
  for (;;) {
    const Device* next = nullptr;
    for (const Device& d : g_devices) {
      if (d.used && d.state.present && d.state.sub_type && d.order > after &&
          (!next || d.order < next->order)) {
        next = &d;
      }
    }
    if (!next) return false;
    if (nth-- == 0) {
      *out = next->state;
      return true;
    }
    after = next->order;
  }
}

std::vector<std::string> TbrbUsbInstrumentLines() {
  std::lock_guard<std::mutex> lock(g_mutex);
  std::vector<std::string> out;
  for (const Device& d : g_devices) {
    if (!d.used || !d.state.present) continue;
    out.push_back(fmt::format("{} {:04X}:{:04X}  {:04X}", KindName(d.kind), d.vid, d.pid, d.state.buttons));
  }
  return out;
}
