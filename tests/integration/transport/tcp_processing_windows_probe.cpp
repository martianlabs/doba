//                              _       _
//                           __| | ___ | |__   __ _
//                          / _` |/ _ \| '_ \ / _` |
//                         | (_| | (_) | |_) | (_| |
//                          \__,_|\___/|_.__/ \__,_|
//
//                              Apache License
//                        Version 2.0, January 2004
//                     http://www.apache.org/licenses/LICENSE-2.0
//
// Copyright 2025 martianLabs
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or
// implied. See the License for the specific language governing
// permissions and limitations under the License.

#include <array>
#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "../../helpers/concurrency.h"
#include "tcpip_client.h"
#include "test_helper.h"
#include "transport/tcp_windows_overlapped_base.h"

namespace {
using namespace std::chrono_literals;
using martianlabs::doba::transport::detail::io_type;
using martianlabs::doba::transport::detail::overlapped_base;
// Only this executable replaces native APIs.
std::atomic<unsigned> timer_creations{0}, timer_arms{0};
std::atomic<bool> watch{false}, immediate_seen{false}, timer_seen{false};
std::atomic<bool> timed_out{false};
std::atomic<bool> fail_immediate{false};
std::atomic<unsigned> fail_timer_posts{0}, timer_posts{0};
std::atomic<bool> fail_timer_create{false}, hold_timer{false};
martianlabs::doba::tests::manual_event release_timer;

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] wait_until                                               ( function ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
bool wait_until(const std::function<bool()>& predicate) {
  const auto end = std::chrono::steady_clock::now() + 5s;
  do {
    if (predicate()) return true;
    std::this_thread::yield();
  } while (std::chrono::steady_clock::now() < end);
  return false;
}

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] tracked_create                                           ( function ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
PTP_TIMER WINAPI tracked_create(PTP_TIMER_CALLBACK callback, void* state,
                                PTP_CALLBACK_ENVIRON environment) {
  if (fail_timer_create.exchange(false)) return nullptr;
  ++timer_creations;
  return ::CreateThreadpoolTimer(callback, state, environment);
}

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] tracked_arm                                              ( function ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
void WINAPI tracked_arm(PTP_TIMER timer, PFILETIME due, DWORD period,
                        DWORD window) {
  if (due) ++timer_arms;
  // Force a timer wake for cancellation; do not rely on a one-millisecond
  // deadline.
  FILETIME forced{0xffffffffU, 0xffffffffU};
  ::SetThreadpoolTimer(timer, due && hold_timer ? &forced : due, period,
                       window);
}

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] reject_timer_post                                        ( function ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
bool reject_timer_post() {
  auto remaining = fail_timer_posts.load();
  while (remaining) {
    if (fail_timer_posts.compare_exchange_strong(remaining, remaining - 1)) {
      return true;
    }
  }
  return false;
}

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] tracked_post                                             ( function ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
BOOL WINAPI tracked_post(HANDLE port, DWORD bytes, ULONG_PTR key,
                         LPOVERLAPPED packet) {
  const auto type = packet ? static_cast<overlapped_base*>(packet)->get_type()
                           : io_type::kAccept;
  if (type == io_type::kProcessingTimer) ++timer_posts;
  if ((type == io_type::kProcessing && fail_immediate.exchange(false)) ||
      (type == io_type::kProcessingTimer && reject_timer_post())) {
    SetLastError(ERROR_NOT_ENOUGH_MEMORY);
    return FALSE;
  }
  const auto result = ::PostQueuedCompletionStatus(port, bytes, key, packet);
  const auto error = GetLastError();
  if (watch && result && type == io_type::kProcessing) {
    if (!wait_until([] { return immediate_seen.load(); })) timed_out = true;
  }
  if (watch && result && type == io_type::kProcessingTimer) {
    if (!wait_until([] { return timer_seen.load(); })) timed_out = true;
  }
  SetLastError(error);
  return result;
}

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] tracked_completion                                       ( function ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
BOOL WINAPI tracked_completion(HANDLE port, LPDWORD bytes, PULONG_PTR key,
                               LPOVERLAPPED* packet, DWORD timeout) {
  const auto result =
      ::GetQueuedCompletionStatus(port, bytes, key, packet, timeout);
  const auto error = GetLastError();
  if (*packet) {
    const auto type = static_cast<overlapped_base*>(*packet)->get_type();
    if (type == io_type::kProcessing) immediate_seen = true;
    if (type == io_type::kProcessingTimer) {
      timer_seen = true;
      if (hold_timer) {
        if (!release_timer.wait_for(5s)) timed_out = true;
      }
    }
  }
  SetLastError(error);
  return result;
}
}  // namespace

#define SetThreadpoolTimer tracked_arm
#define CreateThreadpoolTimer tracked_create
#define PostQueuedCompletionStatus tracked_post
#define GetQueuedCompletionStatus tracked_completion
#include "transport/tcp.h"
#undef GetQueuedCompletionStatus
#undef PostQueuedCompletionStatus
#undef CreateThreadpoolTimer
#undef SetThreadpoolTimer

namespace {
using namespace martianlabs::doba;
using protocol::processing_result;
using clock_type = processing_result::clock;
using tests::integration::tcpip_client;
namespace tr = transport;

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] publication_engine                                         ( struct ) |
// +---------------------------------------------------------------------------+
// | Checks processing turns without running coroutines.                       |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct publication_engine {
  // +=========================================================================+
  // | [>] USINGs                                                   ( public ) |
  // +-------------------------------------------------------------------------+
  using policies_type = int;
  // +=========================================================================+
  // | [>] ATTRIBUTEs                                               ( public ) |
  // +-------------------------------------------------------------------------+
  protocol::send_delegate send;
  std::function<void()> close;
  std::function<processing_result(publication_engine&, std::string_view)> input;
  std::function<processing_result(publication_engine&, bool)> turn;
  clock_type::time_point due{};
  unsigned step{0};
  std::shared_ptr<int> lifetime;
  // +=========================================================================+
  // | [>] set_on_send                                              ( public ) |
  // +-------------------------------------------------------------------------+
  void set_on_send(protocol::send_delegate value) { send = std::move(value); }
  // +=========================================================================+
  // | [>] set_on_close                                             ( public ) |
  // +-------------------------------------------------------------------------+
  void set_on_close(std::function<void()> value) { close = std::move(value); }
  // +=========================================================================+
  // | [>] on_bytes_received                                        ( public ) |
  // +-------------------------------------------------------------------------+
  processing_result on_bytes_received(std::string_view bytes) {
    return input(*this, bytes);
  }
  // +=========================================================================+
  // | [>] on_processing_turn                                       ( public ) |
  // +-------------------------------------------------------------------------+
  processing_result on_processing_turn(bool idle) { return turn(*this, idle); }
};
}  // namespace

// +===========================================================================+
// | [>] Windows IOCP processing can dequeue before publication  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("Windows IOCP processing can dequeue before publication returns") {
  for (const bool already_due : {false, true}) {
    immediate_seen = false;
    timer_seen = false;
    timed_out = false;
    watch = true;
    tests::scope_exit unwatch([] { watch = false; });
    const auto created = timer_creations.load();
    auto factory = [already_due] {
      publication_engine engine;
      engine.input = [](auto&, auto) {
        return processing_result{true, {}, false};
      };
      engine.turn = [already_due](auto& current, bool) {
        if (current.step++ == 0) {
          current.due = clock_type::now() + (already_due ? -1ms : 1ms);
          current.send("A", {}, nullptr);
          return processing_result{false, current.due, false};
        }
        current.send("B", {}, nullptr);
        current.close();
        return processing_result{};
      };
      return engine;
    };
    tcpip_client peer;
    const auto port = peer.find_available_port();
    tr::tcp<publication_engine, decltype(factory)> server(
        {.worker_count = 2, .ip = "127.0.0.1", .port = std::to_string(port)},
        factory);
    server.start();
    DOBA_EXPECT(peer.connect(port));
    DOBA_EXPECT(peer.send_all("x"));
    const auto reply = peer.receive(2);
    DOBA_EXPECT(reply && *reply == "AB");
    DOBA_EXPECT(peer.wait_for_close(3s));
    server.stop();
    DOBA_EXPECT(immediate_seen.load());
    DOBA_EXPECT(!timed_out.load());
    if (already_due) DOBA_EXPECT_EQUAL(timer_creations.load(), created);
  }
}

// +===========================================================================+
// | [>] Windows timer wake can dequeue before publication       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("Windows timer wake can dequeue before publication returns") {
  namespace detail = tr::detail;
  timer_seen = false;
  timed_out = false;
  watch = true;
  tests::scope_exit unwatch([] { watch = false; });
  HANDLE port = CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 1);
  DOBA_EXPECT(port != nullptr);
  tests::scope_exit close_port([&] { CloseHandle(port); });
  std::atomic<bool> stopping{false};
  detail::windows_processing_timer<publication_engine> timer;
  timer.start(port);
  auto factory = [] { return publication_engine{}; };
  auto ctx = std::make_shared<detail::context<publication_engine>>(
      INVALID_SOCKET, 128, 128, factory, stopping, nullptr, nullptr);
  std::array<decltype(timer)::entry, 64> ready{};
  bool dequeued = false;
  // Observe the packet before taking the timer lock. Keep the consumer alive
  // until all producers finish.
  std::jthread consumer([&] {
    DWORD bytes = 0;
    ULONG_PTR key = 0;
    LPOVERLAPPED packet = nullptr;
    dequeued = tracked_completion(port, &bytes, &key, &packet, 5000) && packet;
    if (dequeued) ready = timer.take_due();
  });
  const bool published = timer.replace(ctx, clock_type::now() - 1ms, 17);
  consumer.join();
  timer.stop();
  DOBA_EXPECT(published && dequeued);
  DOBA_EXPECT(timer_seen.load());
  DOBA_EXPECT(!timed_out.load());
  DOBA_EXPECT(ready[0].first == ctx && ready[0].second == 17);
  DOBA_EXPECT(!ready[1].first);
}

// +===========================================================================+
// | [>] Windows keeps deadlines after a failed timer wake       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("Windows keeps deadlines after a failed timer wake publication") {
  namespace detail = tr::detail;
  fail_timer_posts = 2;
  tests::scope_exit clear_fault([] { fail_timer_posts = 0; });
  HANDLE port = CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 1);
  DOBA_EXPECT(port != nullptr);
  tests::scope_exit close_port([&] { CloseHandle(port); });
  std::atomic<bool> stopping{false};
  detail::windows_processing_timer<publication_engine> timer;
  timer.start(port);
  auto factory = [] { return publication_engine{}; };
  auto ctx = std::make_shared<detail::context<publication_engine>>(
      INVALID_SOCKET, 128, 128, factory, stopping, nullptr, nullptr);
  const auto previous = timer_posts.load();
  // Fail the first overdue post and the timer callback retry.
  DOBA_EXPECT(timer.replace(ctx, clock_type::now() - 1ms, 19));
  DWORD bytes = 0;
  ULONG_PTR key = 0;
  LPOVERLAPPED packet = nullptr;
  DOBA_EXPECT(tracked_completion(port, &bytes, &key, &packet, 5000));
  DOBA_EXPECT(packet != nullptr);
  const auto ready = timer.take_due();
  timer.stop();
  DOBA_EXPECT_EQUAL(fail_timer_posts.load(), 0U);
  DOBA_EXPECT_EQUAL(timer_posts.load(), previous + 3);
  DOBA_EXPECT(ready[0].first == ctx && ready[0].second == 19);
  DOBA_EXPECT(!ready[1].first);
}

// +===========================================================================+
// | [>] Windows scheduling allocation and publication failures  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "Windows scheduling allocation and publication failures close safely") {
  for (const bool timer : {false, true}) {
    fail_immediate = !timer;
    fail_timer_create = timer;
    auto factory = [timer] {
      publication_engine engine;
      engine.input = [timer](auto&, auto) {
        return timer ? processing_result{false, clock_type::now() + 1h, false}
                     : processing_result{true, {}, false};
      };
      engine.turn = [](auto&, bool) { return processing_result{}; };
      return engine;
    };
    tcpip_client peer;
    const auto port = peer.find_available_port();
    tr::tcp<publication_engine, decltype(factory)> server(
        {.worker_count = 2, .ip = "127.0.0.1", .port = std::to_string(port)},
        factory);
    server.start();
    DOBA_EXPECT(peer.connect(port));
    DOBA_EXPECT(peer.send_all("x"));
    DOBA_EXPECT(peer.wait_for_close(3s));
    server.stop();
    DOBA_EXPECT(!fail_immediate && !fail_timer_create);
  }
}

// +===========================================================================+
// | [>] Windows creates no sync timer and one timer for many    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("Windows creates no sync timer and one timer for many deadlines") {
  timer_creations = 0;
  timer_arms = 0;
  auto factory = [] {
    publication_engine engine;
    engine.input = [](auto& current, auto bytes) {
      current.send("ok", {}, nullptr);
      return bytes == "s" ? processing_result{}
                          : processing_result{
                                false, clock_type::time_point::max(), false};
    };
    engine.turn = [](auto&, bool) { return processing_result{}; };
    return engine;
  };
  tcpip_client probe;
  const auto port = probe.find_available_port();
  tr::tcp<publication_engine, decltype(factory)> server(
      {.worker_count = 4, .ip = "127.0.0.1", .port = std::to_string(port)},
      factory);
  for (unsigned run = 0; run < 2; ++run) {
    server.start();
    DOBA_EXPECT(probe.connect(port));
    DOBA_EXPECT(probe.send_all("s"));
    const auto sync = probe.receive(2);
    DOBA_EXPECT(sync && *sync == "ok");
    DOBA_EXPECT_EQUAL(timer_creations.load(), run);
    std::vector<std::unique_ptr<tcpip_client>> peers;
    for (int i = 0; i < 8; ++i) {
      auto peer = std::make_unique<tcpip_client>();
      DOBA_EXPECT(peer->connect(port));
      DOBA_EXPECT(peer->send_all("a"));
      const auto reply = peer->receive(2);
      DOBA_EXPECT(reply && *reply == "ok");
      peers.push_back(std::move(peer));
    }
    DOBA_EXPECT(wait_until([run] { return timer_creations == run + 1; }));
    server.stop();
    DOBA_EXPECT_EQUAL(timer_arms.load(), run + 1);
    probe.close();
  }
}

// +===========================================================================+
// | [>] Windows timer wake batches select at most 64 exact      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("Windows timer wake batches select at most 64 exact connections") {
  namespace detail = tr::detail;
  HANDLE port = CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 1);
  DOBA_EXPECT(port != nullptr);
  tests::scope_exit close_port([&] { CloseHandle(port); });
  std::atomic<bool> stopping{false};
  detail::windows_processing_timer<publication_engine> timer;
  timer.start(port);
  tests::scope_exit stop_timer([&] { timer.stop(); });
  auto factory = [] { return publication_engine{}; };
  const auto previous_arms = timer_arms.load();
  std::vector<std::shared_ptr<detail::context<publication_engine>>>
      expected_owners;
  std::array<bool, 65> seen{};
  for (unsigned i = 0; i < 65; ++i) {
    auto ctx = std::make_shared<detail::context<publication_engine>>(
        INVALID_SOCKET, 128, 128, factory, stopping, nullptr, nullptr);
    expected_owners.push_back(ctx);
    DOBA_EXPECT(timer.replace(ctx, clock_type::now() - 1ms, i + 1));
  }
  std::size_t total = 0;
  // Drain packets after stopping producers too. Keep the IOCP and packet
  // storage alive until then.
  for (const auto expected : {64U, 1U}) {
    DWORD bytes = 0;
    ULONG_PTR key = 0;
    LPOVERLAPPED packet = nullptr;
    DOBA_EXPECT(::GetQueuedCompletionStatus(port, &bytes, &key, &packet, 5000));
    DOBA_EXPECT(packet != nullptr);
    const auto batch = timer.take_due();
    std::size_t count = 0;
    for (const auto& [ctx, version] : batch) {
      if (!ctx) continue;
      DOBA_EXPECT(version >= 1 && version <= 65);
      DOBA_EXPECT(ctx == expected_owners[version - 1]);
      DOBA_EXPECT(!seen[version - 1]);
      seen[version - 1] = true;
      ++count;
    }
    DOBA_EXPECT_EQUAL(count, expected);
    total += count;
  }
  DOBA_EXPECT_EQUAL(total, 65U);
  for (const bool delivered : seen) DOBA_EXPECT(delivered);
  // Already-due work must not wait for another timer tick.
  DOBA_EXPECT_EQUAL(timer_arms.load(), previous_arms);
}

// +===========================================================================+
// | [>] Windows discards a queued timer wake after its          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("Windows discards a queued timer wake after its connection closes") {
  timer_seen = false;
  timed_out = false;
  hold_timer = true;
  tests::scope_exit release([] {
    hold_timer = false;
    release_timer.open();
  });
  std::atomic<unsigned> turns{0}, disconnected{0};
  std::weak_ptr<int> first_owner;
  std::atomic<unsigned> created{0};
  auto factory = [&] {
    publication_engine engine;
    engine.lifetime = std::make_shared<int>(0);
    if (created++ == 0) first_owner = engine.lifetime;
    engine.input = [](auto& current, auto bytes) {
      current.send("ok", {}, nullptr);
      return bytes == "a"
                 ? processing_result{false, clock_type::time_point::max(),
                                     false}
                 : processing_result{};
    };
    engine.turn = [&](auto&, bool) {
      ++turns;
      return processing_result{};
    };
    return engine;
  };
  tcpip_client peer;
  const auto port = peer.find_available_port();
  tr::tcp<publication_engine, decltype(factory)> server(
      {.worker_count = 2, .ip = "127.0.0.1", .port = std::to_string(port)},
      factory);
  server.set_on_disconnection([&] { ++disconnected; });
  server.start();
  tests::scope_exit unblock([] {
    hold_timer = false;
    release_timer.open();
  });
  DOBA_EXPECT(peer.connect(port));
  DOBA_EXPECT(peer.send_all("a"));
  const auto first = peer.receive(2);
  DOBA_EXPECT(first && *first == "ok");
  DOBA_EXPECT(wait_until([] { return timer_seen.load(); }));
  peer.close();
  DOBA_EXPECT(wait_until([&] { return disconnected == 1; }));
  // The queued timer packet is still held; it must not retain this engine.
  DOBA_EXPECT(wait_until([&] { return first_owner.expired(); }));
  DOBA_EXPECT(peer.connect(port));
  DOBA_EXPECT(peer.send_all("s"));
  const auto next = peer.receive(2);
  DOBA_EXPECT(next && *next == "ok");
  hold_timer = false;
  release_timer.open();
  server.stop();
  DOBA_EXPECT_EQUAL(turns.load(), 0U);
  DOBA_EXPECT(!timed_out);
}
