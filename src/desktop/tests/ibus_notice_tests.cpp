#include "ibus_notice_timer.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

using vocotype::desktop::IBusNoticeTimer;
using namespace std::chrono_literals;

void require(bool condition, const char *message) {
  if (!condition) {
    std::fprintf(stderr, "%s\n", message);
    std::exit(1);
  }
}

void drain(std::chrono::milliseconds duration) {
  auto deadline = std::chrono::steady_clock::now() + duration;
  do {
    while (g_main_context_iteration(nullptr, FALSE)) {}
    std::this_thread::sleep_for(1ms);
  } while (std::chrono::steady_clock::now() < deadline);
  while (g_main_context_iteration(nullptr, FALSE)) {}
}

int main() {
  static_assert(IBusNoticeTimer::duration_ms == 2000);
  int hidden = 0;
  IBusNoticeTimer timer;
  timer.start([&] { ++hidden; timer.cancel(); }, 20);
  drain(100ms);
  require(hidden == 1, "notice must expire exactly once");
  drain(50ms);
  require(hidden == 1, "expired notice must not repeat");

  timer.start([&] { ++hidden; }, 20);
  timer.cancel(); // a new recording, preview, or explicit UI clear
  drain(100ms);
  require(hidden == 1, "old notice must not hide new recording");

  timer.start([&] { hidden += 100; }, 20);
  timer.start([&] { ++hidden; }, 50);
  drain(100ms);
  require(hidden == 2, "replacement must cancel the previous timeout");

  {
    IBusNoticeTimer destroyed;
    destroyed.start([&] { hidden += 100; }, 20);
  }
  drain(100ms);
  require(hidden == 2, "destruction must remove pending callbacks");
  std::puts("IBUS_NOTICE_TIMER_OK");
}
