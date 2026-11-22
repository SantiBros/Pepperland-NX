// Host check for 0.0.26's asynchronous log (SDK src/core/logging.cpp, log_async): with a sink that
// takes 200 ms per line (an SD card busy with a song), how long does the thread that logs wait?
// The same spdlog setup as the SDK: one writer thread, a queue of 2048 lines, overrun_oldest; and
// FlushLogging's wait for the queue before the process ends.
// Build: g++ -std=c++20 -O1 -I<sdk>/thirdparty/spdlog/include log_async_check.cpp -o log_async_check -lpthread
#include <chrono>
#include <cstdio>
#include <mutex>
#include <thread>
#include <vector>

#include <spdlog/async.h>
#include <spdlog/sinks/base_sink.h>
#include <spdlog/spdlog.h>

namespace {
// A sink like a busy SD card: each line takes `delay` to write.
class SlowSink : public spdlog::sinks::base_sink<std::mutex> {
 public:
  explicit SlowSink(std::chrono::milliseconds delay) : delay_(delay) {}
  int written = 0;

 protected:
  void sink_it_(const spdlog::details::log_msg&) override {
    std::this_thread::sleep_for(delay_);
    ++written;
  }
  void flush_() override { std::this_thread::sleep_for(delay_); }

 private:
  std::chrono::milliseconds delay_;
};

double LogLines(spdlog::logger& logger, int lines) {
  double worst = 0;
  for (int i = 0; i < lines; ++i) {
    const auto start = std::chrono::steady_clock::now();
    logger.info("[native] slow frame {} ms: waited for the game 0.0 ms", 200 + i);
    const double ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    if (ms > worst) worst = ms;
  }
  return worst;
}
}  // namespace

int main() {
  int failures = 0;
  const auto delay = std::chrono::milliseconds(200);
  {
    auto sink = std::make_shared<SlowSink>(delay);
    spdlog::logger sync("sync", sink);
    const double worst = LogLines(sync, 5);
    std::printf("synchronous logger (until 0.0.25): the logging thread waited up to %.0f ms a line\n",
                worst);
  }
  {
    spdlog::init_thread_pool(2048, 1);
    auto sink = std::make_shared<SlowSink>(delay);
    auto async = std::make_shared<spdlog::async_logger>(
        "async", sink, spdlog::thread_pool(), spdlog::async_overflow_policy::overrun_oldest);
    async->flush_on(spdlog::level::warn);
    const double worst = LogLines(*async, 5);
    std::printf("asynchronous logger (0.0.26): the logging thread waited up to %.3f ms a line\n",
                worst);
    if (worst > 5.0) {
      std::printf("FAIL: the logging thread waited for the sink\n");
      ++failures;
    }
    // A warning asks for a flush: queued too, no wait.
    auto start = std::chrono::steady_clock::now();
    async->warn("a warning (flush_on warning)");
    const double warn_ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    std::printf("a warning, which asks for a flush: %.3f ms\n", warn_ms);
    if (warn_ms > 5.0) ++failures;
    // FlushLogging before the process ends: wait for the queue, then flush under the sink's lock.
    start = std::chrono::steady_clock::now();
    async->flush();
    for (int i = 0; i < 400 && spdlog::thread_pool()->queue_size() > 0; ++i)
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
    sink->flush();
    const double drain_ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    std::printf("before exit: %d of 6 lines written after %.0f ms of waiting\n", sink->written,
                drain_ms);
    if (sink->written != 6) {
      std::printf("FAIL: lines lost before exit\n");
      ++failures;
    }
    // Overflow: a queue of 2048 behind a slow card drops the oldest lines, never blocks.
    auto slow = std::make_shared<SlowSink>(std::chrono::milliseconds(2));
    auto burst = std::make_shared<spdlog::async_logger>(
        "burst", slow, spdlog::thread_pool(), spdlog::async_overflow_policy::overrun_oldest);
    start = std::chrono::steady_clock::now();
    for (int i = 0; i < 20000; ++i) burst->info("line {}", i);
    const double burst_ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    std::printf("20000 lines at once behind a 2 ms-a-line sink: %.0f ms for the caller, %zu dropped\n",
                burst_ms, spdlog::thread_pool()->overrun_counter());
    if (burst_ms > 1000) ++failures;
    spdlog::shutdown();
  }
  std::printf(failures ? "%d FAILED\n" : "all checks passed\n", failures);
  return failures ? 1 : 0;
}
