// Host model of the Switch UI-thread paint loop (window_switch.cpp HandlePendingPaint + the
// presenter's paint request flags) with an overlay open, to check that an overlay that closes itself
// (the shader window: 3 s after it is done) does close, and how many paints a second there are.
// Variants: 0.0.21 (16 ms timer), 0.0.22 (overlay request dropped: froze the console), 0.0.23
// (overlay request waits up to 50 ms for the next game frame, then paints).
// Build: g++ -std=c++20 -O1 -pthread paint_loop_check.cpp -o paint_loop_check
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <thread>

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;

struct Model {
  int variant;
  // Presenter.
  std::atomic<bool> ui_paint_requested{false};
  std::atomic<uint64_t> guest_frames{0};
  bool overlay_open = true;
  Clock::time_point overlay_done_at;
  // Window.
  std::atomic<bool> paint_pending{false};
  std::mutex m;
  std::condition_variable cv;
  bool wake = false;
  uint64_t painted_guest_frames = 0;
  Clock::time_point last_guest_frame_seen{}, last_paint{};
  // Results.
  std::atomic<int> paints{0};
  std::atomic<bool> closed{false};
  std::atomic<bool> stop{false};

  void WakeUILoop() {
    std::lock_guard<std::mutex> l(m);
    wake = true;
    cv.notify_one();
  }
  void WindowRequestPaint() {
    if (paint_pending.exchange(true)) return;
    WakeUILoop();
  }
  // Presenter::RequestPaintOrConnectionRecoveryViaWindow.
  void PresenterRequest() {
    if (ui_paint_requested.exchange(true)) return;
    WindowRequestPaint();
  }
  // Presenter::RefreshGuestOutput in kUIThreadOnRequest mode.
  void GuestFrame() {
    guest_frames.fetch_add(1);
    if (overlay_open) PresenterRequest();
  }
  // Presenter::PaintFromUIThread: clears its flag, draws the overlay, which asks again.
  void Paint() {
    ui_paint_requested.store(false);
    ++paints;
    if (!overlay_open) return;
    if (Clock::now() > overlay_done_at) {  // the shader window closes itself when drawn
      overlay_open = false;
      closed = true;
      return;
    }
    PresenterRequest();
  }
  void HandlePendingPaint() {
    if (!paint_pending.exchange(false)) return;
    const auto now = Clock::now();
    uint64_t frames = guest_frames.load();
    if (variant == 21) {
      if (last_paint.time_since_epoch().count() && now - last_paint < 16ms)
        std::this_thread::sleep_for(16ms - (now - last_paint));
    } else {
      if (frames != painted_guest_frames) last_guest_frame_seen = now;
      const bool running =
          last_guest_frame_seen.time_since_epoch().count() && now - last_guest_frame_seen < 100ms;
      if (variant == 22) {
        if (running && frames == painted_guest_frames) return;  // dropped
      } else if (running && frames == painted_guest_frames) {
        for (int i = 0; i < 50; ++i) {
          std::this_thread::sleep_for(1ms);
          frames = guest_frames.load();
          if (frames != painted_guest_frames) {
            last_guest_frame_seen = Clock::now();
            break;
          }
        }
      }
      if (!running && last_paint.time_since_epoch().count() && now - last_paint < 16ms)
        std::this_thread::sleep_for(16ms - (now - last_paint));
    }
    last_paint = Clock::now();
    painted_guest_frames = frames;
    Paint();
  }
  void UILoop() {
    while (!stop) {
      {
        std::unique_lock<std::mutex> l(m);
        cv.wait_for(l, 100ms, [&] { return wake; });
        wake = false;
      }
      HandlePendingPaint();
    }
  }
};

// The guest: no frames while the shaders compile (1 s), then 30 a second; the shader window is
// done when they start and closes itself 3 s later.
static void Run(int variant, bool guest_pauses, bool debug_window = false) {
  Model md;
  md.variant = variant;
  md.overlay_done_at = Clock::now() + (debug_window ? 3600s : 4s);
  std::thread ui([&] { md.UILoop(); });
  md.PresenterRequest();  // the window's first paint
  std::this_thread::sleep_for(1s);
  const auto start = Clock::now();
  const int paints_before = md.paints;
  auto next = Clock::now();
  for (int i = 0; i < 150; ++i) {  // 5 s at 30 a second, with a 1 s pause in the middle if asked
    if (guest_pauses && i == 60) std::this_thread::sleep_for(1s);
    next += 33333us;
    std::this_thread::sleep_until(next);
    md.GuestFrame();
  }
  const double secs = std::chrono::duration<double>(Clock::now() - start).count();
  md.stop = true;
  md.WakeUILoop();
  ui.join();
  if (debug_window) {
    std::printf("0.0.%d, debug window open: %.1f paints a second with the game at 30 (%.0f s)\n",
                variant, (md.paints - paints_before) / secs, secs);
  } else {
    std::printf("0.0.%d%s: shader window closed: %s\n", variant,
                guest_pauses ? " (game pauses 1 s)" : "", md.closed ? "yes" : "NO (screen frozen)");
  }
}

int main() {
  for (int v : {21, 22, 23}) {
    Run(v, false);
    Run(v, true);
    Run(v, false, true);
  }
}
