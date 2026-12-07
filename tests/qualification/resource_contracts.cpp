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
// Copyright 2026 martianLabs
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

// Allocation replacement belongs only to this isolated process. Normal runners
// and production binaries do not link it. Fixtures are prepared before
// watching.
#include <atomic>
#include <cstdlib>
#include <limits>
#include <new>

#include "../helpers/tool_peer.h"
#include "../helpers/tool_response.h"
#include "../unit/helpers/engine_probe.h"
#include "../unit/helpers/tcp_policy_engine.h"
#include "http_server.h"
#include "transport/send_state.h"

#ifdef _WIN32
#include <malloc.h>
#include <tlhelp32.h>
#endif

namespace allocation_probe {
std::atomic<bool> enabled{false};
std::atomic<std::size_t> largest{0}, total{0}, calls{0};
// +===========================================================================+
// | [>] record                                                   ( function ) |
// +---------------------------------------------------------------------------+
void record(std::size_t size) noexcept {
  if (!enabled.load(std::memory_order_relaxed)) return;
  calls.fetch_add(1, std::memory_order_relaxed);
  total.fetch_add(size, std::memory_order_relaxed);
  auto previous = largest.load(std::memory_order_relaxed);
  while (previous < size && !largest.compare_exchange_weak(
                                previous, size, std::memory_order_relaxed)) {
  }
}
// +===========================================================================+
// | [>] begin                                                    ( function ) |
// +---------------------------------------------------------------------------+
void begin() {
  largest = 0;
  total = 0;
  calls = 0;
  enabled = true;
}
// +===========================================================================+
// | [>] end                                                      ( function ) |
// +---------------------------------------------------------------------------+
void end() { enabled = false; }
// +===========================================================================+
// | [>] allocate                                                 ( function ) |
// +---------------------------------------------------------------------------+
void* allocate(std::size_t size, std::size_t alignment = 0) {
  void* result = nullptr;
  for (;;) {
    if (!alignment) {
      result = std::malloc(size ? size : 1);
    } else {
#ifdef _WIN32
      result = _aligned_malloc(size ? size : 1, alignment);
#else
      if (posix_memalign(&result, alignment, size ? size : 1) != 0)
        result = nullptr;
#endif
    }
    if (result) break;
    const auto handler = std::get_new_handler();
    if (!handler) throw std::bad_alloc();
    handler();
  }
  record(size);
  return result;
}
// +===========================================================================+
// | [>] aligned_free                                             ( function ) |
// +---------------------------------------------------------------------------+
void aligned_free(void* value) noexcept {
#ifdef _WIN32
  _aligned_free(value);
#else
  std::free(value);
#endif
}
}  // namespace allocation_probe

#if defined(__has_feature)
#if __has_feature(thread_sanitizer)
#define DOBA_RESOURCE_TSAN 1
#endif
#endif
#if defined(__SANITIZE_THREAD__) && !defined(DOBA_RESOURCE_TSAN)
#define DOBA_RESOURCE_TSAN 1
#endif

#ifdef DOBA_RESOURCE_TSAN
// TSan owns strong new/delete definitions. Its allocator hook observes these
// requests without replacing or disabling the sanitizer's implementations.
// +===========================================================================+
// | [>] __sanitizer_malloc_hook                                  ( function ) |
// +---------------------------------------------------------------------------+
extern "C" void __sanitizer_malloc_hook(const volatile void*,
                                        std::size_t size) {
  allocation_probe::record(size);
}
#else
// +===========================================================================+
// | [>] OPERATORs                                                 ( section ) |
// +---------------------------------------------------------------------------+
void* operator new(std::size_t size) {
  return allocation_probe::allocate(size);
}
void* operator new[](std::size_t size) {
  return allocation_probe::allocate(size);
}
void operator delete(void* value) noexcept { std::free(value); }
void operator delete[](void* value) noexcept { std::free(value); }
void operator delete(void* value, std::size_t) noexcept { std::free(value); }
void operator delete[](void* value, std::size_t) noexcept { std::free(value); }
void* operator new(std::size_t size, std::align_val_t alignment) {
  return allocation_probe::allocate(size, static_cast<std::size_t>(alignment));
}
void* operator new[](std::size_t size, std::align_val_t alignment) {
  return allocation_probe::allocate(size, static_cast<std::size_t>(alignment));
}
void operator delete(void* value, std::align_val_t) noexcept {
  allocation_probe::aligned_free(value);
}
void operator delete[](void* value, std::align_val_t) noexcept {
  allocation_probe::aligned_free(value);
}
void operator delete(void* value, std::size_t, std::align_val_t) noexcept {
  allocation_probe::aligned_free(value);
}
void operator delete[](void* value, std::size_t, std::align_val_t) noexcept {
  allocation_probe::aligned_free(value);
}
#endif

namespace {
using namespace martianlabs::doba;
using namespace tests::tools;
namespace http = protocol::http::v11;
namespace tr = transport;
using probe = tests::unit::engine_probe;

// Stop recording before checks/logging allocate their own strings.
// +===========================================================================+
// | [>] bounded                                                  ( function ) |
// +---------------------------------------------------------------------------+
void bounded(std::size_t maximum, std::size_t sum, const char* contract) {
  allocation_probe::end();
  const auto largest = allocation_probe::largest.load();
  const auto total = allocation_probe::total.load();
  std::cout << contract << ": largest=" << largest << "; total=" << total
            << '\n';
  require(largest <= maximum && total <= sum, contract);
}

// +===========================================================================+
// | [>] calibration                                              ( function ) |
// +---------------------------------------------------------------------------+
void calibration() {
  allocation_probe::begin();
  void* first = ::operator new(65537);
  void* second = ::operator new(131073, std::align_val_t{64});
  allocation_probe::end();
  ::operator delete(first);
  ::operator delete(second, std::align_val_t{64});
  require(allocation_probe::calls == 2 && allocation_probe::largest == 131073 &&
              allocation_probe::total == 196610,
          "Allocation observer did not record calibrated sizes");
}

// +===========================================================================+
// | [>] decoder_limits                                           ( function ) |
// +---------------------------------------------------------------------------+
void decoder_limits() {
  http::policies limits;
  limits.max_request_head_size = limits.max_response_head_size =
      limits.request_body_memory_threshold =
          limits.response_body_memory_threshold =
              std::numeric_limits<std::size_t>::max();
  allocation_probe::begin();
  http::decoder<http::request, http::response> decoder(limits);
  bounded(65536, 65536, "Decoder construction with maximum limits");
  const std::string wire = "GET / HTTP/1.1\r\nHost: local\r\n\r\n";
  std::string_view input(wire);
  require(decoder.deserialize(input).code ==
              protocol::deserialization_status::kSucceeded,
          "Maximum-limit decoder positive control");
}

// +===========================================================================+
// | [>] rejected_head                                            ( function ) |
// +---------------------------------------------------------------------------+
void rejected_head() {
  http::policies limits;
  limits.max_request_head_size = 64;
  for (bool complete : {false, true}) {
    const std::string wire =
        "GET / HTTP/1.1\r\nHost: a\r\nX: " + std::string(1024 * 1024, 'x') +
        (complete ? "\r\n\r\n" : "");
    http::decoder<http::request, http::response> decoder(limits);
    std::string_view first(wire.data(), 20);
    require(decoder.deserialize(first).code ==
                protocol::deserialization_status::kMoreBytesNeeded,
            "Incomplete head precondition");
    std::string_view rest(wire.data() + 20, wire.size() - 20);
    allocation_probe::begin();
    auto result = decoder.deserialize(rest);
    bounded(4096, 16384, "Oversized head retention before rejection");
    require(result.code == protocol::deserialization_status::kInvalidSource &&
                result.response &&
                result.response->serialize().head.starts_with("HTTP/1.1 431 "),
            "Oversized head rejection");
  }
}

// +===========================================================================+
// | [>] engine_limits                                            ( function ) |
// +---------------------------------------------------------------------------+
void engine_limits() {
  probe::router routes;
  http::policies limits;
  const auto maximum = std::numeric_limits<std::size_t>::max();
  limits.max_pending_requests = limits.max_pending_response_bytes =
      limits.max_deferred_input_size = limits.max_request_body_size =
          limits.max_request_head_size = limits.max_response_head_size =
              limits.request_body_memory_threshold =
                  limits.response_body_memory_threshold = maximum;
  allocation_probe::begin();
  probe current(routes, limits);
  bounded(65536, 65536, "HTTP engine construction with maximum limits");
}

// +===========================================================================+
// | [>] pending_copy                                             ( function ) |
// +---------------------------------------------------------------------------+
void pending_copy() {
  constexpr std::size_t size = 131072;
  const std::string payload(size, 'q');
  const auto owner = std::make_shared<const std::string>("held");
  probe::router routes;
  routes.add(
      "GET", "/held", [&](const probe::request&, probe::response& reply) {
        reply.ok_200().set_body(
            common::reader::shared(owner, std::as_bytes(std::span(*owner))),
            owner->size());
      });
  routes.add("GET", "/large",
             [&](const probe::request&, probe::response& reply) {
               reply.ok_200().set_header("Date", "fixed").set_body(payload);
             });
  for (bool accepted : {true, false}) {
    http::policies limits;
    limits.max_pending_response_bytes = accepted ? size + 4096 : 64;
    limits.response_body_memory_threshold = size + 1;
    probe current(routes, limits);
    current.hold_source = true;
    current.receive(probe::get("/held"));
    require(current.held != nullptr, "Output-blocked precondition");
    const auto input = probe::get("/large");
    allocation_probe::begin();
    current.receive(input);
    allocation_probe::end();
    const auto total = allocation_probe::total.load();
    std::cout << "Pending " << (accepted ? "accepted" : "rejected")
              << " bytes allocated=" << total << '\n';
    require(current.closes == (accepted ? 0 : 1), "Pending budget outcome");
    // Response serialization owns one payload before admission. A second owned
    // pending copy is allowed only on acceptance. Compare a calibrated payload
    // sized allocation count, not RSS or pointer identity after cleanup.
    if (accepted)
      require(total >= 2 * size, "Accepted pending-copy calibration");
    else
      require(total < 2 * size, "Rejected pending response copied its payload");
    current.drain();
  }
}

// +===========================================================================+
// | [>] transport_construction                                   ( function ) |
// +---------------------------------------------------------------------------+
void transport_construction() {
  auto factory = [] { return tests::unit::policy_engine{}; };
  for (int backlog : {0, 1, std::numeric_limits<int>::max()}) {
    tr::tcp_policies settings;
    settings.listen_backlog = backlog;
    settings.receive_buffer_capacity = settings.max_buffered_send_bytes =
        1048576;
    allocation_probe::begin();
    tr::tcp<tests::unit::policy_engine, decltype(factory)> value(settings,
                                                                 factory);
    bounded(65536, 65536, "TCP construction without connection buffers");
  }
}

// +===========================================================================+
// | [>] send_blocks                                              ( function ) |
// +---------------------------------------------------------------------------+
void send_blocks() {
  const std::string payload(131073, 'x');
  for (std::size_t capacity : {1u, 127u, 8192u}) {
    tr::detail::send_state state(capacity);
    auto source = std::make_unique<common::reader>(
        common::reader::borrowed(std::as_bytes(std::span(payload))));
    require(state.push({}, {}, std::move(source)), "Source admission");
    std::string received;
    while (state.queued()) {
      require(state.fill(), "Source fill");
      require(state.buffer.size() <= capacity, "Source block exceeds send cap");
      received.append(state.buffer);
      require(state.consume(state.buffer.size()), "Source consume");
    }
    require(received == payload, "Bounded source bytes");
  }
}

// +===========================================================================+
// | [>] reused_body                                              ( function ) |
// +---------------------------------------------------------------------------+
void reused_body() {
  std::string input(131073, '\0');
  for (std::size_t i = 0; i < input.size(); ++i)
    input[i] = static_cast<char>(i % 251);
  std::string head, body;
  body.reserve(input.size());
  auto reply = http::response::from(4096, input.size(), head, body);
  reply.ok_200();
  auto source =
      http::body::reader::raw(std::as_bytes(std::span(input)), input.size());
  allocation_probe::begin();
  reply.set_body(&source);
  bounded(0, 0, "Borrowed body reuses reserved response storage");
  const auto wire = reply.serialize();
  require(wire.body == input && wire.body.data() == body.data(),
          "Reused response bytes/ownership");
  input.assign(input.size(), '!');
  require(wire.body.front() == '\0' && wire.body[1] == '\1',
          "Response must own copied payload");
  std::array<std::byte, 1> next{};
  const auto state = source.read(next);
  require(state.complete && !state.produced && !state.has_error,
          "Borrowed source was not consumed");
}

// +===========================================================================+
// | [>] echo_engine                                                ( struct ) |
// +---------------------------------------------------------------------------+
struct echo_engine {
  using policies_type = int;
  protocol::send_delegate output;
  // +=========================================================================+
  // | [>] set_on_send                                              ( public ) |
  // +-------------------------------------------------------------------------+
  void set_on_send(protocol::send_delegate value) { output = std::move(value); }
  // +=========================================================================+
  // | [>] set_on_close                                             ( public ) |
  // +-------------------------------------------------------------------------+
  void set_on_close(std::function<void()>) {}
  // +=========================================================================+
  // | [>] on_bytes_received                                        ( public ) |
  // +-------------------------------------------------------------------------+
  protocol::processing_result on_bytes_received(std::string_view input) {
    output(input, {}, nullptr);
    return {};
  }
  // +=========================================================================+
  // | [>] on_processing_turn                                       ( public ) |
  // +-------------------------------------------------------------------------+
  protocol::processing_result on_processing_turn(bool) { return {}; }
};

// +===========================================================================+
// | [>] rejected_connection                                      ( function ) |
// +---------------------------------------------------------------------------+
void rejected_connection() {
  std::atomic<unsigned> created{0};
  auto factory = [&] {
    ++created;
    return echo_engine{};
  };
  const auto port = peer::available_port();
  tr::tcp<echo_engine, decltype(factory)> value(
      {.receive_buffer_capacity = 1048576,
       .worker_count = 1,
       .max_connections = 1,
       .ip = "127.0.0.1",
       .port = std::to_string(port)},
      factory);
  value.start();
  try {
    peer live(port);
    live.send("ok");
    require(live.receive(2) == "ok" && created == 1,
            "Admission saturation precondition");
    allocation_probe::begin();
    {
      // Handshake succeeds at the kernel level; only the full application
      // budget must reject it. A reset or EOF proves rejection was processed.
      peer excess(port);
      bool closed = false;
      try {
        closed = excess.receive(1).empty();
      } catch (const std::system_error& error) {
#ifdef _WIN32
        closed = error.code().value() == WSAECONNRESET ||
                 error.code().value() == WSAECONNABORTED;
#else
        closed = error.code().value() == ECONNRESET ||
                 error.code().value() == ECONNABORTED;
#endif
      }
      allocation_probe::end();
      require(closed, "Saturated peer was not rejected");
    }
    bounded(65536, 65536, "Rejected peer creates no one-MiB receive buffer");
    require(created == 1, "Rejected peer created an engine");
    live.send("up");
    require(live.receive(2) == "up", "Rejection damaged live peer");
  } catch (...) {
    allocation_probe::end();
    value.stop();
    throw;
  }
  value.stop();
}

// +===========================================================================+
// | [>] thread_count                                             ( function ) |
// +---------------------------------------------------------------------------+
std::size_t thread_count() {
#ifdef _WIN32
  const auto snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
  require(snapshot != INVALID_HANDLE_VALUE, "Cannot enumerate threads");
  THREADENTRY32 item{};
  item.dwSize = sizeof(item);
  std::size_t count = 0;
  if (Thread32First(snapshot, &item)) {
    do {
      if (item.th32OwnerProcessID == GetCurrentProcessId()) ++count;
    } while (Thread32Next(snapshot, &item));
  }
  CloseHandle(snapshot);
  require(count > 0, "Empty native thread inventory");
  return count;
#else
  return static_cast<std::size_t>(std::distance(
      fs::directory_iterator("/proc/self/task"), fs::directory_iterator{}));
#endif
}

// +===========================================================================+
// | [>] failing_transport                                          ( struct ) |
// +---------------------------------------------------------------------------+
template <typename Engine, typename Factory>
struct failing_transport {
  using policies_type = bool;
  failing_transport(bool, Factory) {}
  // +=========================================================================+
  // | [>] set_on_connection                                        ( public ) |
  // +-------------------------------------------------------------------------+
  void set_on_connection(std::function<void()>) {}
  // +=========================================================================+
  // | [>] set_on_disconnection                                     ( public ) |
  // +-------------------------------------------------------------------------+
  void set_on_disconnection(std::function<void()>) {}
  // +=========================================================================+
  // | [>] start                                                    ( public ) |
  // +-------------------------------------------------------------------------+
  void start() {
    throw std::runtime_error("controlled transport start failure");
  }
  // +=========================================================================+
  // | [>] stop                                                     ( public ) |
  // +-------------------------------------------------------------------------+
  void stop() {}
};

// +===========================================================================+
// | [>] failed_start                                             ( function ) |
// +---------------------------------------------------------------------------+
void failed_start() {
  using server = http_server<http::request, http::response, probe::router,
                             http::engine<http::request, http::response>,
                             failing_transport>;
  auto& date = common::date_server::get();
  date.start();
  date.stop();
  const auto baseline = thread_count();
  auto check_threads = [&](std::size_t expected) {
    const auto deadline = clock::now() + 2s;
    while (thread_count() != expected && clock::now() < deadline)
      std::this_thread::sleep_for(1ms);
    require(thread_count() == expected,
            "Failed start retained date thread/owner");
  };
  for (bool another_owner : {false, true}) {
    if (another_owner) date.start();
    check_threads(baseline + (another_owner ? 1 : 0));
    for (unsigned attempt = 0; attempt < 8; ++attempt) {
      // Check while the failed server still exists: destruction must not hide
      // an unmatched start hook. A real shared owner must remain alive too.
      server value(true);
      bool rejected = false;
      try {
        value.start();
      } catch (const std::runtime_error& error) {
        rejected = std::string_view(error.what()) ==
                   "controlled transport start failure";
      }
      require(rejected, "Controlled startup failure was not reached");
      check_threads(baseline + (another_owner ? 1 : 0));
    }
    if (another_owner) date.stop();
    check_threads(baseline);
  }
}
}  // namespace

// +===========================================================================+
// | [>] main                                                  ( entry-point ) |
// +---------------------------------------------------------------------------+
int main(int argc, char** argv) {
  return martianlabs::doba::tests::tools::guarded([&] {
    require(argc <= 2, "Expected optional resource scenario");
    const std::string selected = argc == 2 ? argv[1] : "all";
    bool matched = false;
    calibration();
    for (const auto& [name, function] :
         std::initializer_list<std::pair<const char*, void (*)()>>{
             {"decoder", decoder_limits},
             {"head", rejected_head},
             {"engine", engine_limits},
             {"pending", pending_copy},
             {"transport", transport_construction},
             {"send", send_blocks},
             {"body", reused_body},
             {"admission", rejected_connection},
             {"date", failed_start}}) {
      if (selected != "all" && selected != name) continue;
      matched = true;
      function();
      std::cout << "Resource " << name << ": PASS\n";
    }
    require(matched, "Unknown resource scenario");
  });
}
