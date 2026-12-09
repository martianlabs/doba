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
#include <coroutine>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "../../../../helpers/tool_response.h"
#include "common/task.h"
#include "protocol/http/v11/engine.h"
#include "protocol/http/v11/request.h"
#include "protocol/http/v11/response.h"
#include "test_helper.h"

namespace {
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] usings                                                     ( public ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
using martianlabs::doba::common::reader;
using martianlabs::doba::common::task;
using martianlabs::doba::protocol::http::router;
using martianlabs::doba::protocol::http::v11::engine;
using martianlabs::doba::protocol::http::v11::policies;
using martianlabs::doba::protocol::http::v11::request;
using martianlabs::doba::protocol::http::v11::response;
using martianlabs::doba::protocol::http::v11::body::body_writer;

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] make_response                                            ( function ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
void make_response(response& result, std::string_view body) {
  result.ok_200();
  result.set_header("Date", "fixed").set_body(body);
}

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] connection                                                 ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct connection {
  // +=========================================================================+
  // | [>] CONSTRUCTORs/DESTRUCTORs                                 ( public ) |
  // +-------------------------------------------------------------------------+
  explicit connection(const router<request, response>& routes,
                      policies configuration = {})
      : value(configuration, routes) {
    value.set_on_send([this](std::string_view head, std::string_view body,
                             std::unique_ptr<reader> source) {
      blocks.push_back(head.size() + body.size());
      wire.append(head);
      wire.append(body);
      if (source) {
        source->read_all(wire);
        if (source->failed() || !source->eof())
          throw std::runtime_error("Response reader did not complete");
      }
    });
    value.set_on_close([this]() { closes++; });
  }
  // +=========================================================================+
  // | [>] receive                                                  ( public ) |
  // +-------------------------------------------------------------------------+
  std::size_t receive(std::string_view data) {
    needs = value.on_bytes_received(data);
    drain_sources();
    return data.size();
  }
  // +=========================================================================+
  // | [>] ATTRIBUTEs                                               ( public ) |
  // +=========================================================================+
  // | [>] turn                                                     ( public ) |
  // +-------------------------------------------------------------------------+
  void turn() {
    needs = value.on_processing_turn(true);
    drain_sources();
  }
  // +=========================================================================+
  // | [>] drain_sources                                            ( public ) |
  // +-------------------------------------------------------------------------+
  void drain_sources() {
    for (unsigned turns = 0; needs.turn_after_output_drained; ++turns) {
      if (turns == 128)
        throw std::runtime_error("Output drain did not converge");
      needs = value.on_processing_turn(true);
    }
  }
  martianlabs::doba::protocol::processing_result needs;
  engine<request, response> value;
  std::string wire;
  std::vector<std::size_t> blocks;
  int closes{0};
};

// +===========================================================================+
// | [>] wire_stream                                                ( struct ) |
// +---------------------------------------------------------------------------+
struct wire_stream {
  std::string_view remaining;
  // +=========================================================================+
  // | [>] receive                                                  ( public ) |
  // +-------------------------------------------------------------------------+
  std::string receive(std::size_t count) {
    const auto piece = remaining.substr(0, count);
    remaining.remove_prefix(piece.size());
    return std::string(piece);
  }
};
// Parse independently of doba's serializer and consume the complete pipeline.
// +===========================================================================+
// | [>] expect_responses                                         ( function ) |
// +---------------------------------------------------------------------------+
void expect_responses(
    std::string_view wire,
    std::initializer_list<std::pair<int, std::string_view>> expected) {
  wire_stream stream{wire};
  for (const auto& [status, body] : expected) {
    const auto reply = martianlabs::doba::tests::tools::response(stream);
    martianlabs::doba::tests::tools::require(
        reply.status == status && reply.body == body,
        "Wrong engine response status or body");
  }
  martianlabs::doba::tests::tools::require(
      stream.remaining.empty(), "Unexpected trailing engine response bytes");
}
// +===========================================================================+
// | [>] expect_head                                              ( function ) |
// +---------------------------------------------------------------------------+
void expect_head(std::string_view wire, int status, std::size_t length) {
  // Supply hypothetical bytes only to let the independent CL parser inspect
  // the head. Any actual HEAD payload or second response remains trailing.
  const std::string hypothetical(length, 'h');
  expect_responses(std::string(wire) + hypothetical, {{status, hypothetical}});
}
// +===========================================================================+
// | [>] binary_payload                                           ( function ) |
// +---------------------------------------------------------------------------+
std::string binary_payload(std::size_t size) {
  std::string result(size, '\0');
  for (std::size_t i = 0; i < size; ++i)
    result[i] = static_cast<char>((i * 37 + i / 251) % 256);
  return result;
}

}  // namespace

// +===========================================================================+
// | [>] engine orders asynchronous and synchronous responses    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine orders asynchronous and synchronous responses") {
  router<request, response> routes;
  routes.add(
      "POST", "/slow", [](const request& req, response& res) -> task<void> {
        co_await martianlabs::doba::common::yield();
        std::array<std::byte, 4> body{};
        const auto state = req.get_body_reader()->read(body);
        if (!state.complete || state.produced != 4) {
          throw std::runtime_error("invalid body");
        }
        make_response(res, std::string_view(
                               reinterpret_cast<const char*>(body.data()), 4));
      });
  routes.add("GET", "/fast",
             [](const request&, response& res) { make_response(res, "fast"); });
  connection current(routes);
  const std::string slow =
      "POST /slow HTTP/1.1\r\nHost: localhost\r\nContent-Length: 4\r\n"
      "\r\ndata";
  const std::string fast = "GET /fast HTTP/1.1\r\nHost: localhost\r\n\r\n";
  DOBA_EXPECT_EQUAL(current.receive(slow + fast), slow.size() + fast.size());
  DOBA_EXPECT(current.wire.empty());
  current.turn();
  const auto second = current.wire.find("HTTP/1.1", 1);
  DOBA_EXPECT(second != std::string::npos);
  DOBA_EXPECT(current.wire.substr(0, second).ends_with("\r\n\r\ndata"));
  DOBA_EXPECT(current.wire.substr(second).ends_with("\r\n\r\nfast"));

  expect_responses(current.wire, {{200, "data"}, {200, "fast"}});
}

// +===========================================================================+
// | [>] engine retains a borrowed request body across           ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine retains a borrowed request body across suspension") {
  router<request, response> routes;
  routes.add("POST", "/slow",
             [](const request& req, response& res) -> task<void> {
               res.ok_200()
                   .set_header("Date", "fixed")
                   .set_body(req.get_body_reader());
               co_await martianlabs::doba::common::yield();
             });
  routes.add("GET", "/fast",
             [](const request&, response& res) { make_response(res, "fast"); });
  connection current(routes);
  const std::string slow =
      "POST /slow HTTP/1.1\r\nHost: localhost\r\nContent-Length: 4\r\n"
      "\r\ndata";
  const std::string fast = "GET /fast HTTP/1.1\r\nHost: localhost\r\n\r\n";
  DOBA_EXPECT_EQUAL(current.receive(slow + fast), slow.size() + fast.size());
  DOBA_EXPECT(current.wire.empty());
  current.turn();
  const auto second = current.wire.find("HTTP/1.1", 1);
  DOBA_EXPECT(second != std::string::npos);
  DOBA_EXPECT(current.wire.substr(0, second).ends_with("\r\n\r\ndata"));
  DOBA_EXPECT(current.wire.substr(second).ends_with("\r\n\r\nfast"));

  expect_responses(current.wire, {{200, "data"}, {200, "fast"}});
}

// +===========================================================================+
// | [>] engine returns to synchronous delivery after            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine returns to synchronous delivery after asynchronous work") {
  router<request, response> routes;
  routes.add("GET", "/slow", [](const request&, response& res) -> task<void> {
    co_await martianlabs::doba::common::yield();
    make_response(res, "slow");
  });
  routes.add("GET", "/fast",
             [](const request&, response& res) { make_response(res, "fast"); });
  connection current(routes);
  const std::string fast = "GET /fast HTTP/1.1\r\nHost: localhost\r\n\r\n";
  const std::string slow = "GET /slow HTTP/1.1\r\nHost: localhost\r\n\r\n";
  current.receive(fast);
  DOBA_EXPECT_EQUAL(current.blocks.size(), 1);
  DOBA_EXPECT(current.wire.ends_with("\r\n\r\nfast"));
  current.receive(slow);
  current.receive(fast);
  DOBA_EXPECT_EQUAL(current.blocks.size(), 1);
  connection independent(routes);
  independent.receive(fast);
  DOBA_EXPECT_EQUAL(independent.blocks.size(), 1);
  current.turn();
  DOBA_EXPECT_EQUAL(current.blocks.size(), 3);
  DOBA_EXPECT(current.wire.ends_with("\r\n\r\nfast"));
  current.receive(fast);
  DOBA_EXPECT_EQUAL(current.blocks.size(), 4);
  DOBA_EXPECT(current.wire.ends_with("\r\n\r\nfast"));
  current.receive(slow);
  current.receive(fast);
  DOBA_EXPECT_EQUAL(current.blocks.size(), 4);
  current.turn();
  DOBA_EXPECT_EQUAL(current.blocks.size(), 6);
  DOBA_EXPECT_EQUAL(current.closes, 0);

  expect_responses(current.wire, {{200, "fast"},
                                  {200, "slow"},
                                  {200, "fast"},
                                  {200, "fast"},
                                  {200, "slow"},
                                  {200, "fast"}});
  expect_responses(independent.wire, {{200, "fast"}});
}

// +===========================================================================+
// | [>] engine resumes synchronous delivery in a coalesced      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine resumes synchronous delivery in a coalesced batch") {
  router<request, response> routes;
  routes.add("GET", "/instant",
             [](const request&, response& res) -> task<void> {
               make_response(res, "instant");
               co_return;
             });
  routes.add("GET", "/fast",
             [](const request&, response& res) { make_response(res, "fast"); });
  connection current(routes);
  const std::string instant =
      "GET /instant HTTP/1.1\r\nHost: localhost\r\n\r\n";
  const std::string fast = "GET /fast HTTP/1.1\r\nHost: localhost\r\n\r\n";
  DOBA_EXPECT_EQUAL(current.receive(instant + fast + fast),
                    instant.size() + fast.size() * 2);
  DOBA_EXPECT_EQUAL(current.blocks.size(), 3U);
  const auto second = current.wire.find("HTTP/1.1", 1);
  DOBA_EXPECT(second != std::string::npos);
  const auto third = current.wire.find("HTTP/1.1", second + 1);
  DOBA_EXPECT(third != std::string::npos);
  DOBA_EXPECT(current.wire.substr(0, second).ends_with("\r\n\r\ninstant"));
  DOBA_EXPECT(
      current.wire.substr(second, third - second).ends_with("\r\n\r\nfast"));
  DOBA_EXPECT(current.wire.substr(third).ends_with("\r\n\r\nfast"));

  expect_responses(current.wire,
                   {{200, "instant"}, {200, "fast"}, {200, "fast"}});
}

// +===========================================================================+
// | [>] engine alternates execution models in one batch         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine alternates execution models in one batch") {
  router<request, response> routes;
  routes.add("GET", "/instant",
             [](const request&, response& res) -> task<void> {
               make_response(res, "instant");
               co_return;
             });
  routes.add("GET", "/fast",
             [](const request&, response& res) { make_response(res, "fast"); });
  connection current(routes);
  const std::string instant =
      "GET /instant HTTP/1.1\r\nHost: localhost\r\n\r\n";
  const std::string fast = "GET /fast HTTP/1.1\r\nHost: localhost\r\n\r\n";
  const std::string bytes = instant + fast + instant + fast;
  DOBA_EXPECT_EQUAL(current.receive(bytes), bytes.size());
  DOBA_EXPECT_EQUAL(current.blocks.size(), 4U);
  const auto second = current.wire.find("HTTP/1.1", 1);
  DOBA_EXPECT(second != std::string::npos);
  const auto third = current.wire.find("HTTP/1.1", second + 1);
  DOBA_EXPECT(third != std::string::npos);
  const auto fourth = current.wire.find("HTTP/1.1", third + 1);
  DOBA_EXPECT(fourth != std::string::npos);
  DOBA_EXPECT(current.wire.substr(0, second).ends_with("\r\n\r\ninstant"));
  DOBA_EXPECT(
      current.wire.substr(second, third - second).ends_with("\r\n\r\nfast"));
  DOBA_EXPECT(
      current.wire.substr(third, fourth - third).ends_with("\r\n\r\ninstant"));
  DOBA_EXPECT(current.wire.substr(fourth).ends_with("\r\n\r\nfast"));

  expect_responses(
      current.wire,
      {{200, "instant"}, {200, "fast"}, {200, "instant"}, {200, "fast"}});
}

// +===========================================================================+
// | [>] engine drains queued responses after current completion ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine drains queued responses after current completion") {
  router<request, response> routes;
  const std::string large = binary_payload(16385);
  routes.add("GET", "/first", [](const request&, response& res) -> task<void> {
    co_await martianlabs::doba::common::yield();
    make_response(res, "first");
  });
  routes.add("GET", "/large",
             [&large](const request&, response& res) -> task<void> {
               make_response(res, large);
               co_return;
             });
  routes.add("GET", "/last",
             [](const request&, response& res) { make_response(res, "last"); });
  connection current(routes);
  int sources = 0;
  current.value.set_on_send([&](std::string_view head, std::string_view body,
                                std::unique_ptr<reader> source) {
    current.wire.append(head).append(body);
    if (source) {
      sources++;
      source->read_all(current.wire);
    }
  });
  const std::string requests =
      "GET /first HTTP/1.1\r\nHost: localhost\r\n\r\n"
      "GET /large HTTP/1.1\r\nHost: localhost\r\n\r\n"
      "GET /last HTTP/1.1\r\nHost: localhost\r\n\r\n";
  DOBA_EXPECT_EQUAL(current.receive(requests), requests.size());
  DOBA_EXPECT(current.wire.empty());
  current.turn();
  const auto second = current.wire.find("HTTP/1.1", 1);
  DOBA_EXPECT(second != std::string::npos);
  const auto third = current.wire.find("HTTP/1.1", second + 1);
  DOBA_EXPECT(third != std::string::npos);
  DOBA_EXPECT(current.wire.substr(0, second).ends_with("\r\n\r\nfirst"));
  DOBA_EXPECT(current.wire.substr(second, third - second).ends_with(large));
  DOBA_EXPECT(current.wire.substr(third).ends_with("\r\n\r\nlast"));
  DOBA_EXPECT_EQUAL(sources, 1);

  expect_responses(current.wire, {{200, "first"}, {200, large}, {200, "last"}});
}

// +===========================================================================+
// | [>] engine stops dispatch after a queued asynchronous error ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine stops dispatch after a queued asynchronous error") {
  router<request, response> routes;
  int later_calls = 0;
  routes.add("GET", "/slow", [](const request&, response& res) -> task<void> {
    co_await martianlabs::doba::common::yield();
    make_response(res, "slow");
  });
  routes.add("GET", "/fail", [](const request&, response&) -> task<void> {
    throw std::runtime_error("before task creation");
  });
  routes.add("GET", "/later", [&later_calls](const request&, response& res) {
    later_calls++;
    make_response(res, "later");
  });
  connection current(routes);
  const std::string requests =
      "GET /slow HTTP/1.1\r\nHost: localhost\r\n\r\n"
      "GET /fail HTTP/1.1\r\nHost: localhost\r\n\r\n"
      "GET /later HTTP/1.1\r\nHost: localhost\r\n\r\n";
  current.receive(requests);
  DOBA_EXPECT_EQUAL(later_calls, 0);
  current.turn();
  DOBA_EXPECT_EQUAL(current.closes, 1);
  DOBA_EXPECT(current.wire.find("later") == std::string::npos);

  expect_responses(current.wire,
                   {{200, "slow"}, {500, "Internal Server Error"}});
  current.turn();
  DOBA_EXPECT_EQUAL(later_calls, 0);
  DOBA_EXPECT_EQUAL(current.closes, 1);
}

// +===========================================================================+
// | [>] engine uses configured response head and inline         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine uses configured response head and inline capacities") {
  router<request, response> routes;
  routes.add("GET", "/sync",
             [](const request&, response& res) { make_response(res, "ab"); });
  routes.add("GET", "/async", [](const request&, response& res) -> task<void> {
    make_response(res, "cd");
    co_return;
  });
  policies configuration;
  configuration.max_response_head_size = 128;
  configuration.response_body_memory_threshold = 0;
  engine<request, response> value(configuration, routes);
  int sources = 0;
  std::string wire;
  value.set_on_send([&](std::string_view head, std::string_view body,
                        std::unique_ptr<reader> source) {
    wire.append(head).append(body);
    if (source) {
      sources++;
      source->read_all(wire);
    }
  });
  value.set_on_close([]() {});
  const std::string bytes =
      "GET /sync HTTP/1.1\r\nHost: localhost\r\n\r\n"
      "GET /async HTTP/1.1\r\nHost: localhost\r\n\r\n";
  value.on_bytes_received(bytes);
  value.on_processing_turn(true);
  DOBA_EXPECT_EQUAL(sources, 2);
  DOBA_EXPECT(wire.find("\r\n\r\nab") != std::string::npos);
  DOBA_EXPECT(wire.ends_with("\r\n\r\ncd"));

  expect_responses(wire, {{200, "ab"}, {200, "cd"}});

  for (const bool asynchronous : {false, true}) {
    router<request, response> oversized;
    auto fill = [](response& res) {
      make_response(res, "rejected");
      res.set_header("X-Oversized", std::string(256, 'x'));
    };
    if (asynchronous) {
      oversized.add("GET", "/",
                    [fill](const request&, response& res) -> task<> {
                      fill(res);
                      co_return;
                    });
    } else {
      oversized.add("GET", "/",
                    [fill](const request&, response& res) { fill(res); });
    }
    connection rejected(oversized, configuration);
    rejected.receive("GET / HTTP/1.1\r\nHost: localhost\r\n\r\n");
    expect_responses(rejected.wire, {{500, "Internal Server Error"}});
    DOBA_EXPECT_EQUAL(rejected.closes, 1);
  }
}

// +===========================================================================+
// | [>] engine stops dispatch after a queued close response     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine stops dispatch after a queued close response") {
  router<request, response> routes;
  int later_calls = 0;
  routes.add("GET", "/slow", [](const request&, response& res) -> task<void> {
    co_await martianlabs::doba::common::yield();
    make_response(res, "slow");
  });
  routes.add("GET", "/close", [](const request&, response& res) -> task<void> {
    make_response(res, "close");
    res.set_header("Connection", "close");
    co_return;
  });
  routes.add("GET", "/later", [&later_calls](const request&, response& res) {
    later_calls++;
    make_response(res, "later");
  });
  connection current(routes);
  current.receive(
      "GET /slow HTTP/1.1\r\nHost: localhost\r\n\r\n"
      "GET /close HTTP/1.1\r\nHost: localhost\r\n\r\n"
      "GET /later HTTP/1.1\r\nHost: localhost\r\n\r\n");
  DOBA_EXPECT_EQUAL(later_calls, 0);
  current.turn();
  DOBA_EXPECT_EQUAL(current.closes, 1);

  expect_responses(current.wire, {{200, "slow"}, {200, "close"}});
  current.turn();
  DOBA_EXPECT_EQUAL(later_calls, 0);
  DOBA_EXPECT_EQUAL(current.closes, 1);
}

// +===========================================================================+
// | [>] engine keeps an asynchronous response written before    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine keeps an asynchronous response written before suspension") {
  router<request, response> routes;
  routes.add("GET", "/slow", [](const request&, response& res) -> task<void> {
    make_response(res, "before");
    co_await martianlabs::doba::common::yield();
  });
  routes.add("GET", "/later", [](const request&, response& res) {
    make_response(res, "later");
  });
  connection current(routes);
  current.receive(
      "GET /slow HTTP/1.1\r\nHost: localhost\r\n\r\n"
      "GET /later HTTP/1.1\r\nHost: localhost\r\n\r\n");
  current.turn();
  const auto next = current.wire.find("HTTP/1.1", 1);
  DOBA_EXPECT(next != std::string::npos);
  DOBA_EXPECT(current.wire.substr(0, next).ends_with("\r\n\r\nbefore"));
  DOBA_EXPECT(current.wire.substr(next).ends_with("\r\n\r\nlater"));

  expect_responses(current.wire, {{200, "before"}, {200, "later"}});
}

// +===========================================================================+
// | [>] engine closes after an asynchronous handler error       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine closes after an asynchronous handler error") {
  router<request, response> routes;
  routes.add("GET", "/fail", [](const request&, response&) -> task<void> {
    co_await martianlabs::doba::common::yield();
    throw std::runtime_error("handler failure");
  });
  routes.add("GET", "/later", [](const request&, response& res) {
    make_response(res, "later");
  });
  connection current(routes);
  const std::string first = "GET /fail HTTP/1.1\r\nHost: localhost\r\n\r\n";
  const std::string later = "GET /later HTTP/1.1\r\nHost: localhost\r\n\r\n";
  DOBA_EXPECT_EQUAL(current.receive(first + later),
                    first.size() + later.size());
  DOBA_EXPECT(current.wire.empty());
  current.turn();
  DOBA_EXPECT(current.wire.starts_with("HTTP/1.1 500 "));
  DOBA_EXPECT(current.wire.ends_with("\r\n\r\nInternal Server Error"));
  DOBA_EXPECT(current.wire.find("later") == std::string::npos);
  DOBA_EXPECT_EQUAL(current.closes, 1);

  expect_responses(current.wire, {{500, "Internal Server Error"}});
}

// +===========================================================================+
// | [>] engine orders 100 Continue after an asynchronous        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine orders 100 Continue after an asynchronous response") {
  router<request, response> routes;
  routes.add("GET", "/slow", [](const request&, response& res) -> task<void> {
    co_await martianlabs::doba::common::yield();
    make_response(res, "slow");
  });
  routes.add("POST", "/upload",
             [](const request&, response& res) { make_response(res, "done"); });
  connection current(routes);
  const std::string first = "GET /slow HTTP/1.1\r\nHost: localhost\r\n\r\n";
  const std::string head =
      "POST /upload HTTP/1.1\r\nHost: localhost\r\n"
      "Expect: 100-continue\r\nContent-Length: 4\r\n\r\n";
  DOBA_EXPECT_EQUAL(current.receive(first + head), first.size() + head.size());
  DOBA_EXPECT(current.wire.empty());
  current.turn();
  const auto interim = current.wire.find("HTTP/1.1 100 Continue");
  DOBA_EXPECT(interim != std::string::npos);
  DOBA_EXPECT(current.wire.substr(0, interim).ends_with("\r\n\r\nslow"));
  expect_responses(std::string_view(current.wire).substr(0, interim),
                   {{200, "slow"}});
  const auto final_offset = current.wire.size();
  DOBA_EXPECT_EQUAL(current.receive("data"), 4U);
  expect_responses(std::string_view(current.wire).substr(final_offset),
                   {{200, "done"}});
}

// +===========================================================================+
// | [>] engine preserves HEAD and 405 for asynchronous routes   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine preserves HEAD and 405 for asynchronous routes") {
  router<request, response> routes;
  routes.add("HEAD", "/only", [](const request&, response& res) -> task<void> {
    make_response(res, "body");
    co_return;
  });
  connection head(routes);
  head.receive("HEAD /only HTTP/1.1\r\nHost: localhost\r\n\r\n");
  DOBA_EXPECT(head.wire.starts_with("HTTP/1.1 200 OK\r\n"));
  DOBA_EXPECT(head.wire.find("Content-Length: 4\r\n") != std::string::npos);
  DOBA_EXPECT(head.wire.ends_with("\r\n\r\n"));
  connection method(routes);
  method.receive("POST /only HTTP/1.1\r\nHost: localhost\r\n\r\n");
  DOBA_EXPECT(method.wire.starts_with("HTTP/1.1 405 "));
  DOBA_EXPECT(method.wire.find("Allow: HEAD\r\n") != std::string::npos);

  expect_head(head.wire, 200, 4);
  expect_responses(method.wire, {{405, ""}});
}

// +===========================================================================+
// | [>] engine honors close on an asynchronous request          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine honors close on an asynchronous request") {
  router<request, response> routes;
  int later_calls = 0;
  routes.add("GET", "/slow", [](const request&, response& res) -> task<void> {
    co_await martianlabs::doba::common::yield();
    make_response(res, "slow");
  });
  routes.add("GET", "/later", [&later_calls](const request&, response& res) {
    later_calls++;
    make_response(res, "later");
  });
  connection current(routes);
  current.receive(
      "GET /slow HTTP/1.1\r\nHost: localhost\r\n"
      "Connection: close\r\n\r\n"
      "GET /later HTTP/1.1\r\nHost: localhost\r\n\r\n");
  DOBA_EXPECT_EQUAL(later_calls, 0);
  current.turn();
  DOBA_EXPECT(current.wire.ends_with("\r\n\r\nslow"));
  DOBA_EXPECT_EQUAL(current.closes, 1);

  expect_responses(current.wire, {{200, "slow"}});
  current.turn();
  DOBA_EXPECT_EQUAL(later_calls, 0);
  DOBA_EXPECT_EQUAL(current.closes, 1);
}

// +===========================================================================+
// | [>] engine transfers an asynchronous response source        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine transfers an asynchronous response source") {
  router<request, response> routes;
  const std::string body = binary_payload(131073);
  routes.add("GET", "/large",
             [&body](const request&, response& res) -> task<void> {
               make_response(res, body);
               co_return;
             });
  std::unique_ptr<reader> source;
  std::string prefix;
  int deliveries = 0;
  engine<request, response> value({}, routes);
  value.set_on_send([&](std::string_view head, std::string_view body,
                        std::unique_ptr<reader> pending) {
    ++deliveries;
    prefix.append(head).append(body);
    source = std::move(pending);
  });
  value.set_on_close([]() {});
  const std::string bytes = "GET /large HTTP/1.1\r\nHost: localhost\r\n\r\n";
  value.on_bytes_received(bytes);
  DOBA_EXPECT(source != nullptr);
  std::string received;
  source->read_all(received);
  DOBA_EXPECT_EQUAL(received, body);
  DOBA_EXPECT_EQUAL(deliveries, 1);
  DOBA_EXPECT(!source->failed() && source->eof());
  expect_responses(prefix + received, {{200, body}});
}

// +===========================================================================+
// | [>] engine resolves synchronous route forms                 ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine resolves synchronous route forms") {
  router<request, response> routes;
  routes.add("GET", "/static",
             [](const request&, response& res) { make_response(res, "one"); });
  routes.add("POST", "/static",
             [](const request&, response& res) { make_response(res, "post"); });
  routes.add("GET", "/item/:id", [](const request&, response& res, int id) {
    make_response(res, std::to_string(id));
  });
  routes.add("GET", "/assets/*", [](const request&, response& res) {
    make_response(res, "asset");
  });
  const std::vector<std::pair<std::string, std::string>> cases{
      {"/static", "one"},
      {"/item/42", "42"},
      {"/assets/a/b", "asset"},
      {"http://localhost/static?x=1", "one"}};
  for (const auto& [target, body] : cases) {
    connection current(routes);
    const std::string bytes =
        "GET " + target + " HTTP/1.1\r\nHost: localhost\r\n\r\n";
    DOBA_EXPECT_EQUAL(current.receive(bytes), bytes.size());
    DOBA_EXPECT(current.wire.starts_with("HTTP/1.1 200 OK\r\n"));
    DOBA_EXPECT(current.wire.ends_with("\r\n\r\n" + body));
    expect_responses(current.wire, {{200, body}});
    DOBA_EXPECT_EQUAL(current.closes, 0);
  }
  connection current(routes);
  const std::string bytes = "POST /static HTTP/1.1\r\nHost: localhost\r\n\r\n";
  DOBA_EXPECT_EQUAL(current.receive(bytes), bytes.size());
  DOBA_EXPECT(current.wire.ends_with("\r\n\r\npost"));

  expect_responses(current.wire, {{200, "post"}});
}

// +===========================================================================+
// | [>] engine routes only complete requests                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine routes only complete requests") {
  router<request, response> routes;
  int calls = 0;
  routes.add("POST", "/", [&calls](const request&, response& res) {
    calls++;
    make_response(res, "accepted");
  });
  const std::string bytes =
      "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: 4\r\n\r\ndata";
  for (std::size_t split = 1; split < bytes.size(); split++) {
    connection current(routes);
    calls = 0;
    std::string buffered = bytes.substr(0, split);
    const auto consumed = current.receive(buffered);
    DOBA_EXPECT(consumed <= buffered.size());
    buffered.erase(0, consumed);
    DOBA_EXPECT_EQUAL(calls, 0);
    DOBA_EXPECT(current.wire.empty());
    buffered += bytes.substr(split);
    DOBA_EXPECT_EQUAL(current.receive(buffered), buffered.size());
    DOBA_EXPECT_EQUAL(calls, 1);
    expect_responses(current.wire, {{200, "accepted"}});
  }
}

// +===========================================================================+
// | [>] engine returns routing and handler errors               ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine returns routing and handler errors") {
  router<request, response> routes;
  routes.add("GET", "/",
             [](const request&, response& res) { make_response(res, "ok"); });
  routes.add("GET", "/fail", [](const request&, response&) -> void {
    throw std::runtime_error("handler failure");
  });
  const std::vector<std::pair<std::string, std::string>> cases{
      {"GET /missing", "404"},
      {"POST /", "405"},
      {"GET /fail", "500"},
      {"CONNECT localhost:443", "501"},
      {"OPTIONS *", "200"}};
  for (const auto& [line, status] : cases) {
    connection current(routes);
    const std::string bytes = line + " HTTP/1.1\r\nHost: localhost:443\r\n\r\n";
    DOBA_EXPECT_EQUAL(current.receive(bytes), bytes.size());
    DOBA_EXPECT(current.wire.starts_with("HTTP/1.1 " + status + " "));
    expect_responses(
        current.wire,
        {{std::stoi(status), status == "500" ? "Internal Server Error" : ""}});
    if (status == "405") {
      DOBA_EXPECT(current.wire.find("Allow: GET\r\n") != std::string::npos);
    }
  }
}

// +===========================================================================+
// | [>] engine rejects a handler 100 without a final response   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine rejects a handler 100 without a final response") {
  router<request, response> routes;
  routes.add("GET", "/",
             [](const request&, response& res) { res.continue_100(); });
  connection current(routes);
  const std::string one = "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n";
  current.receive(one + one);
  DOBA_EXPECT(current.wire.starts_with("HTTP/1.1 500 "));
  DOBA_EXPECT(current.wire.ends_with("\r\n\r\nInternal Server Error"));
  DOBA_EXPECT(current.wire.find("Connection: close\r\n") != std::string::npos);
  DOBA_EXPECT_EQUAL(current.blocks.size(), 1U);
  DOBA_EXPECT_EQUAL(current.closes, 1);

  expect_responses(current.wire, {{500, "Internal Server Error"}});
}

// +===========================================================================+
// | [>] engine rejects handlers without a status                ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine rejects handlers without a status") {
  router<request, response> routes;
  routes.add("GET", "/", [](const request&, response&) {});
  connection current(routes);
  const std::string bytes = "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n";
  DOBA_EXPECT_EQUAL(current.receive(bytes), bytes.size());
  DOBA_EXPECT(current.wire.starts_with("HTTP/1.1 500 "));
  DOBA_EXPECT(current.wire.ends_with("\r\n\r\nInternal Server Error"));
  DOBA_EXPECT_EQUAL(current.closes, 1);

  expect_responses(current.wire, {{500, "Internal Server Error"}});
}

// +===========================================================================+
// | [>] engine processes coalesced requests in order            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine processes coalesced requests in order") {
  router<request, response> routes;
  int count = 0;
  routes.add("GET", "/", [&count](const request&, response& res) {
    make_response(res, std::to_string(++count));
  });
  connection current(routes);
  const std::string one = "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n";
  const std::string bytes = one + one;
  DOBA_EXPECT_EQUAL(current.receive(bytes), bytes.size());
  DOBA_EXPECT_EQUAL(count, 2);
  DOBA_EXPECT_EQUAL(current.blocks.size(), 2U);
  const auto second = current.wire.find("HTTP/1.1", 1);
  DOBA_EXPECT(second != std::string::npos);
  DOBA_EXPECT(current.wire.substr(0, second).ends_with("\r\n\r\n1"));
  DOBA_EXPECT(current.wire.substr(second).ends_with("\r\n\r\n2"));
  DOBA_EXPECT_EQUAL(current.closes, 0);

  expect_responses(current.wire, {{200, "1"}, {200, "2"}});
}

// +===========================================================================+
// | [>] engine sends large and chunked response bodies          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine sends large and chunked response bodies") {
  router<request, response> routes;
  const std::string body = binary_payload(24001);
  routes.add("GET", "/large", [&body](const request&, response& res) {
    make_response(res, body);
  });
  routes.add("GET", "/chunked", [](const request&, response& res) {
    auto writer = body_writer::chunked();
    if (!writer.write("abc")) throw std::runtime_error("body write failed");
    res.ok_200();
    res.set_body(std::move(writer));
    return;
  });
  connection current(routes);
  const std::string large = "GET /large HTTP/1.1\r\nHost: localhost\r\n\r\n";
  const std::string chunked =
      "GET /chunked HTTP/1.1\r\nHost: localhost\r\n\r\n";
  DOBA_EXPECT_EQUAL(current.receive(large), large.size());
  DOBA_EXPECT_EQUAL(current.receive(chunked), chunked.size());
  const auto begin = current.wire.find("\r\n\r\n") + 4;
  DOBA_EXPECT_EQUAL(current.wire.substr(begin, body.size()), body);
  DOBA_EXPECT(
      current.wire.substr(begin + body.size()).starts_with("HTTP/1.1 200"));
  DOBA_EXPECT(current.wire.ends_with("\r\n\r\n3\r\nabc\r\n0\r\n\r\n"));
  DOBA_EXPECT_EQUAL(current.blocks.size(), 2U);
  DOBA_EXPECT_EQUAL(current.closes, 0);
}

// +===========================================================================+
// | [>] engine suppresses HEAD bodies                           ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine suppresses HEAD bodies") {
  router<request, response> routes;
  routes.add("HEAD", "/", [](const request&, response& res) {
    make_response(res, std::string(9000, 'h'));
  });
  connection current(routes);
  const std::string bytes = "HEAD / HTTP/1.1\r\nHost: localhost\r\n\r\n";
  DOBA_EXPECT_EQUAL(current.receive(bytes), bytes.size());
  DOBA_EXPECT(current.wire.find("Content-Length: 9000\r\n") !=
              std::string::npos);
  DOBA_EXPECT(current.wire.ends_with("\r\n\r\n"));
  DOBA_EXPECT_EQUAL(current.blocks.size(), 1U);

  expect_head(current.wire, 200, 9000);
}

// +===========================================================================+
// | [>] engine requests close without waiting                   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine requests close without waiting") {
  router<request, response> routes;
  int calls = 0;
  routes.add("GET", "/", [&calls](const request&, response& res) {
    calls++;
    make_response(res, std::string(17000, 'c'));
  });
  connection current(routes);
  const std::string one = "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n";
  const std::string closing =
      "GET / HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n";
  DOBA_EXPECT_EQUAL(current.receive(one), one.size());
  DOBA_EXPECT_EQUAL(current.receive(closing), closing.size());
  DOBA_EXPECT_EQUAL(calls, 2);
  DOBA_EXPECT_EQUAL(current.closes, 1);
  DOBA_EXPECT_EQUAL(current.receive(one), one.size());
  DOBA_EXPECT_EQUAL(calls, 2);
  DOBA_EXPECT_EQUAL(current.closes, 1);

  expect_responses(current.wire, {{200, std::string(17000, 'c')},
                                  {200, std::string(17000, 'c')}});
}

// +===========================================================================+
// | [>] engine honors response close                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine honors response close") {
  router<request, response> routes;
  routes.add("GET", "/", [](const request&, response& res) {
    make_response(res, "close");
    res.add_header("Connection", "keep-alive");
    res.add_header("Connection", " upgrade, ClOsE ");
    return;
  });
  const std::string bytes = "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n";
  connection current(routes);
  current.receive(bytes + bytes);
  DOBA_EXPECT_EQUAL(current.closes, 1);

  expect_responses(current.wire, {{200, "close"}});
  DOBA_EXPECT_EQUAL(current.blocks.size(), 1U);
  current.receive(bytes);
  current.turn();
  DOBA_EXPECT_EQUAL(current.closes, 1);
  DOBA_EXPECT_EQUAL(current.blocks.size(), 1U);
}

// +===========================================================================+
// | [>] engine rejects invalid and policy limited requests      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine rejects invalid and policy limited requests") {
  router<request, response> routes;
  int calls = 0;
  routes.add("GET", "/", [&calls](const request&, response& res) {
    calls++;
    make_response(res, "ok");
  });
  connection invalid(routes);
  invalid.receive("GET / HTTP/1.0\r\nHost: localhost\r\n\r\n");
  DOBA_EXPECT_EQUAL(invalid.closes, 1);
  DOBA_EXPECT_EQUAL(invalid.blocks.size(), 1);
  DOBA_EXPECT(invalid.wire.starts_with("HTTP/1.1 400 Bad Request\r\n"));
  policies configuration;
  configuration.max_request_body_size = 1;
  connection limited(routes, configuration);
  limited.receive("GET / HTTP/1.1\r\nHost: localhost\r\n\r\n");
  limited.receive(
      "POST / HTTP/1.1\r\nHost: localhost\r\n"
      "Content-Length: 2\r\n\r\n");
  DOBA_EXPECT_EQUAL(limited.closes, 1);
  DOBA_EXPECT(limited.wire.find("HTTP/1.1 413 ") != std::string::npos);
  DOBA_EXPECT_EQUAL(calls, 1);

  expect_responses(invalid.wire, {{400, "Invalid request content!"}});
  expect_responses(limited.wire,
                   {{200, "ok"}, {413, "Invalid request content!"}});
}

// +===========================================================================+
// | [>] engine transfers unread sources                         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine transfers unread sources") {
  router<request, response> routes;
  const std::string body = binary_payload(131073);
  routes.add("GET", "/", [&body](const request&, response& res) {
    make_response(res, body);
  });
  std::string prefix;
  std::unique_ptr<reader> pending;
  int deliveries = 0;
  int closes = 0;
  {
    engine<request, response> value({}, routes);
    value.set_on_send([&](std::string_view head, std::string_view body,
                          std::unique_ptr<reader> source) {
      deliveries++;
      prefix = std::string(head) + std::string(body);
      pending = std::move(source);
    });
    value.set_on_close([&]() { closes++; });
    const std::string bytes =
        "GET / HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n";
    value.on_bytes_received(bytes);
    DOBA_EXPECT_EQUAL(deliveries, 1);
    DOBA_EXPECT_EQUAL(closes, 1);
    DOBA_EXPECT(prefix.ends_with("\r\n\r\n"));
    DOBA_EXPECT(pending != nullptr);
    DOBA_EXPECT(!pending->eof());
  }
  std::string received;
  pending->read_all(received);
  DOBA_EXPECT_EQUAL(received, body);
  DOBA_EXPECT(!pending->failed());

  expect_responses(prefix + received, {{200, body}});
  DOBA_EXPECT(pending->eof());
}

// +===========================================================================+
// | [>] engine closes after immediate response failures         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine closes after immediate response failures") {
  for (const std::string method : {"GET", "HEAD"}) {
    for (const std::string_view scenario : {"throw", "unknown", "framing"}) {
      router<request, response> routes;
      int successors = 0;
      auto fail = [scenario](response& res) {
        if (scenario == "throw") throw std::runtime_error("private detail");
        if (scenario == "unknown") throw 1;
        make_response(res, "discard");
        res.set_header("Content-Length", "7");
        res.set_header("Transfer-Encoding", "chunked");
        return;
      };
      routes.add(method, "/fail",
                 [fail](const request&, response& res) { fail(res); });

      routes.add("GET", "/next", [&](const request&, response& res) {
        successors++;
        make_response(res, "next");
      });
      connection current(routes);
      const std::string first =
          method + " /fail HTTP/1.1\r\nHost: localhost\r\n\r\n";
      const std::string next = "GET /next HTTP/1.1\r\nHost: localhost\r\n\r\n";
      current.receive(first + next);
      DOBA_EXPECT(current.wire.starts_with("HTTP/1.1 500 "));
      DOBA_EXPECT(current.wire.find("Content-Length: 21\r\n") !=
                  std::string::npos);
      DOBA_EXPECT(current.wire.find("Connection: close\r\n") !=
                  std::string::npos);
      const auto body = current.wire.substr(current.wire.find("\r\n\r\n") + 4);
      DOBA_EXPECT_EQUAL(body, method == "HEAD" ? "" : "Internal Server Error");
      DOBA_EXPECT(current.wire.find("private detail") == std::string::npos);
      DOBA_EXPECT(current.wire.find("discard") == std::string::npos);
      DOBA_EXPECT_EQUAL(current.blocks.size(), 1);
      DOBA_EXPECT_EQUAL(current.closes, 1);
      DOBA_EXPECT_EQUAL(successors, 0);
      current.receive(next);
      DOBA_EXPECT_EQUAL(successors, 0);
      DOBA_EXPECT_EQUAL(current.blocks.size(), 1);
    }
  }
}

// +===========================================================================+
// | [>] engine never retries a failed transport delivery        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine never retries a failed transport delivery") {
  for (const std::string_view scenario : {"ok", "throw", "framing"}) {
    router<request, response> routes;
    routes.add("GET", "/", [scenario](const request&, response& res) {
      if (scenario == "throw") throw std::runtime_error("private detail");
      make_response(res, "ok");
      if (scenario == "framing") {
        res.set_header("Transfer-Encoding", "chunked");
        res.set_header("Content-Length", "2");
      }
      return;
    });
    connection current(routes);
    int deliveries = 0;
    current.value.set_on_send(
        [&](std::string_view, std::string_view, std::unique_ptr<reader>) {
          deliveries++;
          throw std::runtime_error("transport failure");
        });
    const std::string bytes = "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n";
    current.receive(bytes);
    DOBA_EXPECT_EQUAL(deliveries, 1);
    DOBA_EXPECT_EQUAL(current.closes, 1);
    current.receive(bytes);
    DOBA_EXPECT_EQUAL(deliveries, 1);
  }
}

// +===========================================================================+
// | [>] engine sends one interim for a fragmented body          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine sends one interim for a fragmented body") {
  for (const bool chunked : {false, true}) {
    router<request, response> routes;
    int calls = 0;
    routes.add("POST", "/", [&](const request&, response& res) {
      calls++;
      make_response(res, "done");
    });
    const std::string head =
        "POST / HTTP/1.1\r\nHost: localhost\r\nExpect: 100-continue\r\n" +
        std::string(chunked ? "Transfer-Encoding: chunked\r\n\r\n"
                            : "Content-Length: 2\r\n\r\n");
    const std::string body = chunked ? "2\r\nxy\r\n0\r\n\r\n" : "xy";
    for (std::size_t split = 1; split < head.size(); split++) {
      connection current(routes);
      calls = 0;
      DOBA_EXPECT_EQUAL(current.receive(head.substr(0, split)), split);
      DOBA_EXPECT(current.blocks.empty());
      DOBA_EXPECT_EQUAL(current.receive(head.substr(split)),
                        head.size() - split);
      DOBA_EXPECT_EQUAL(current.blocks.size(), 1);
      DOBA_EXPECT(current.wire.starts_with("HTTP/1.1 100 Continue\r\n"));
      DOBA_EXPECT(current.wire.ends_with("\r\n\r\n"));
      DOBA_EXPECT(current.wire.find("Content-Length:") == std::string::npos);
      DOBA_EXPECT(current.wire.find("Transfer-Encoding:") == std::string::npos);
      DOBA_EXPECT_EQUAL(calls, 0);
      std::string buffered;
      for (std::size_t i = 0; i < body.size(); i++) {
        buffered += body[i];
        const auto consumed = current.receive(buffered);
        DOBA_EXPECT(consumed <= buffered.size());
        buffered.erase(0, consumed);
        if (i + 1 < body.size()) {
          DOBA_EXPECT_EQUAL(current.blocks.size(), 1);
          DOBA_EXPECT_EQUAL(calls, 0);
        }
      }
      DOBA_EXPECT(buffered.empty());
      DOBA_EXPECT_EQUAL(calls, 1);
      DOBA_EXPECT_EQUAL(current.blocks.size(), 2);
      DOBA_EXPECT(current.wire.ends_with("\r\n\r\ndone"));
      DOBA_EXPECT_EQUAL(current.closes, 0);
    }
  }
}

// +===========================================================================+
// | [>] engine closes when interim delivery fails               ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine closes when interim delivery fails") {
  router<request, response> routes;
  connection current(routes);
  int deliveries = 0;
  current.value.set_on_send(
      [&](std::string_view, std::string_view, std::unique_ptr<reader>) {
        deliveries++;
        throw std::runtime_error("transport failure");
      });
  current.receive(
      "POST / HTTP/1.1\r\nHost: localhost\r\n"
      "Expect: 100-continue\r\nContent-Length: 1\r\n\r\n");
  DOBA_EXPECT_EQUAL(deliveries, 1);
  DOBA_EXPECT_EQUAL(current.closes, 1);
  current.receive("x");
  DOBA_EXPECT_EQUAL(deliveries, 1);
}

// +===========================================================================+
// | [>] engine emits a terminal rejection without dispatch      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine emits a terminal rejection without dispatch") {
  router<request, response> routes;
  int calls = 0;
  routes.add("GET", "/", [&](const request&, response& res) {
    calls++;
    make_response(res, "unexpected");
  });
  for (const bool head : {false, true}) {
    connection current(routes);
    const std::string bytes =
        std::string(head ? "HEAD" : "GET") +
        " / HTTP/1.1\r\nHost: localhost\r\nContent-Length: invalid\r\n\r\n"
        "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n";
    DOBA_EXPECT_EQUAL(current.receive(bytes), bytes.size());
    DOBA_EXPECT_EQUAL(current.blocks.size(), 1);
    DOBA_EXPECT(current.wire.starts_with("HTTP/1.1 400 Bad Request\r\n"));
    DOBA_EXPECT(current.wire.find("Connection: close\r\n") !=
                std::string::npos);
    DOBA_EXPECT(current.wire.find("Content-Length: 24\r\n") !=
                std::string::npos);
    DOBA_EXPECT(current.wire.ends_with(
        head ? "\r\n\r\n" : "\r\n\r\nInvalid request content!"));
    DOBA_EXPECT_EQUAL(current.closes, 1);
    current.receive("GET / HTTP/1.1\r\nHost: localhost\r\n\r\n");
    DOBA_EXPECT_EQUAL(current.blocks.size(), 1);
    DOBA_EXPECT_EQUAL(calls, 0);
  }
}

// +===========================================================================+
// | [>] engine never dispatches a smuggled request              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine never dispatches a smuggled request") {
  constexpr std::string_view smuggled =
      "GET /admin HTTP/1.1\r\nHost: localhost\r\n\r\n";
  const std::string vectors[] = {
      "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: 4\r\n"
      "Transfer-Encoding: chunked\r\n\r\n0\r\n\r\n" +
          std::string(smuggled),
      "POST / HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n"
      "Content-Length: 4\r\n\r\n0\r\n\r\n" +
          std::string(smuggled),
      "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: 0\r\n"
      "Content-Length: 40\r\n\r\n" +
          std::string(smuggled),
      "POST / HTTP/1.1\r\nHost: localhost\r\n"
      "Transfer-Encoding: chunked, identity\r\n\r\n" +
          std::string(smuggled),
      "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length : 0\r\n\r\n" +
          std::string(smuggled),
  };
  for (const auto& bytes : vectors) {
    martianlabs::doba::tests::unit::test_helper::set_context(bytes);
    router<request, response> routes;
    int posts = 0;
    int admin = 0;
    routes.add("POST", "/", [&](const request&, response& res) {
      posts++;
      make_response(res, "post");
    });
    routes.add("GET", "/admin", [&](const request&, response& res) {
      admin++;
      make_response(res, "admin");
    });
    connection current(routes);
    current.receive(bytes);
    DOBA_EXPECT_EQUAL(posts, 0);
    DOBA_EXPECT_EQUAL(admin, 0);
    DOBA_EXPECT_EQUAL(current.blocks.size(), 1);
    DOBA_EXPECT(current.wire.starts_with("HTTP/1.1 400 "));
    DOBA_EXPECT(current.wire.find("Connection: close\r\n") !=
                std::string::npos);
    DOBA_EXPECT(current.wire.find("admin") == std::string::npos);
    DOBA_EXPECT_EQUAL(current.closes, 1);
    current.receive(smuggled);
    DOBA_EXPECT_EQUAL(admin, 0);
    DOBA_EXPECT_EQUAL(current.blocks.size(), 1);
  }
}

// +===========================================================================+
// | [>] engine ignores trailer fields for later requests        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine ignores trailer fields for later requests") {
  router<request, response> routes;
  int posts = 0;
  int admin = 0;
  std::string host;
  std::size_t headers = 0;
  routes.add("POST", "/", [&](const request& req, response& res) {
    posts++;
    host = req.get_header("Host").second;
    headers = req.get_headers_length();
    make_response(res, "post");
  });
  routes.add("GET", "/admin", [&](const request&, response& res) {
    admin++;
    make_response(res, "admin");
  });
  connection current(routes);
  const std::string post =
      "POST / HTTP/1.1\r\nHost: localhost\r\nTransfer-Encoding: chunked\r\n"
      "\r\n0\r\nContent-Length: 40\r\n\r\n";
  const std::string get = "GET /admin HTTP/1.1\r\nHost: localhost\r\n\r\n";
  DOBA_EXPECT_EQUAL(current.receive(post), post.size());
  DOBA_EXPECT_EQUAL(current.receive(get), get.size());
  DOBA_EXPECT_EQUAL(posts, 1);
  DOBA_EXPECT_EQUAL(admin, 1);
  DOBA_EXPECT_EQUAL(host, "localhost");
  DOBA_EXPECT_EQUAL(headers, 2);
  DOBA_EXPECT_EQUAL(current.blocks.size(), 2);
  DOBA_EXPECT_EQUAL(current.closes, 0);

  expect_responses(current.wire, {{200, "post"}, {200, "admin"}});
}

// +===========================================================================+
// | [>] engine rejects an invalid coalesced successor           ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine rejects an invalid coalesced successor") {
  router<request, response> routes;
  int calls = 0;
  routes.add("GET", "/", [&](const request&, response& res) {
    calls++;
    make_response(res, "first");
  });
  connection current(routes);
  const std::string bytes =
      "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n"
      "GET / HTTP/1.1\r\nHost: localhost\r\nHost: other\r\n\r\n"
      "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n";
  DOBA_EXPECT_EQUAL(current.receive(bytes), bytes.size());
  DOBA_EXPECT_EQUAL(calls, 1);
  DOBA_EXPECT_EQUAL(current.blocks.size(), 2U);
  DOBA_EXPECT(current.wire.starts_with("HTTP/1.1 200 OK\r\n"));
  DOBA_EXPECT(current.wire.find("HTTP/1.1 400 ") != std::string::npos);
  DOBA_EXPECT(current.wire.find("first") != std::string::npos);
  DOBA_EXPECT_EQUAL(current.closes, 1);

  expect_responses(current.wire,
                   {{200, "first"}, {400, "Invalid request content!"}});
}

// +===========================================================================+
// | [>] engine does not retry failed rejection delivery         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine does not retry failed rejection delivery") {
  router<request, response> routes;
  connection current(routes);
  int deliveries = 0;
  current.value.set_on_send(
      [&](std::string_view, std::string_view, std::unique_ptr<reader>) {
        deliveries++;
        throw std::runtime_error("transport failure");
      });
  current.receive("GET / HTTP/1.1\r\n\r\n");
  DOBA_EXPECT_EQUAL(deliveries, 1);
  DOBA_EXPECT_EQUAL(current.closes, 1);
}

// +===========================================================================+
// | [>] engine response close stops immediate dispatch          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine response close stops immediate dispatch") {
  router<request, response> routes;
  int calls = 0;
  auto closing = [&calls](response& res) {
    calls++;
    make_response(res, "last");
    res.set_header("Connection", "close");
    return;
  };
  routes.add("GET", "/",
             [closing](const request&, response& res) { closing(res); });
  connection current(routes);
  const std::string bytes = "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n";
  current.receive(bytes + bytes);
  DOBA_EXPECT_EQUAL(calls, 1);
  DOBA_EXPECT_EQUAL(current.blocks.size(), 1);
  DOBA_EXPECT(current.wire.ends_with("\r\n\r\nlast"));
  DOBA_EXPECT_EQUAL(current.closes, 1);
  DOBA_EXPECT_EQUAL(current.receive(bytes), bytes.size());
  DOBA_EXPECT_EQUAL(calls, 1);
  DOBA_EXPECT_EQUAL(current.closes, 1);

  expect_responses(current.wire, {{200, "last"}});
}

// +===========================================================================+
// | [>] engine matches only complete close options              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine matches only complete close options") {
  for (const std::string_view option :
       {"keep-alive", "x-close", "keep-alive, close-later"}) {
    router<request, response> routes;
    routes.add("GET", "/", [option](const request&, response& res) {
      make_response(res, "ok");
      res.set_header("Connection", option);
      return;
    });
    connection current(routes);
    const std::string bytes = "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n";
    DOBA_EXPECT_EQUAL(current.receive(bytes), bytes.size());
    DOBA_EXPECT_EQUAL(current.receive(bytes), bytes.size());
    DOBA_EXPECT_EQUAL(current.blocks.size(), 2);
    DOBA_EXPECT_EQUAL(current.closes, 0);
    current.receive(
        "GET / HTTP/1.1\r\nHost: localhost\r\n"
        "Connection: close\r\n\r\n");
    DOBA_EXPECT_EQUAL(current.blocks.size(), 3);
    DOBA_EXPECT(current.wire.find("Connection: close\r\n") !=
                std::string::npos);
    DOBA_EXPECT_EQUAL(current.closes, 1);
    expect_responses(current.wire, {{200, "ok"}, {200, "ok"}, {200, "ok"}});
  }
}

// +===========================================================================+
// | [>] engine authenticates all route forms before invoking    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine authenticates all route forms before invoking handlers") {
  namespace auth = martianlabs::doba::protocol::http::auth;
  for (const bool asynchronous : {false, true}) {
    for (const bool accepted : {false, true}) {
      router<request, response> routes;
      int checks = 0;
      int calls = 0;
      auto authenticate = [&](const request&) -> auth::authentication_result {
        checks++;
        return accepted
                   ? auth::authentication_result{auth::authentication_status::
                                                     kAccepted,
                                                 {}}
                   : auth::authentication_result{
                         auth::authentication_status::kUnauthenticated,
                         "Custom realm=\"demo\""};
      };
      if (asynchronous) {
        routes.add(
            "GET", "/static",
            [&](const request&, response& res) -> task<void> {
              calls++;
              make_response(res, "ok");
              co_return;
            },
            authenticate);
        routes.add(
            "GET", "/items/:id",
            [&](const request&, response& res, int) -> task<void> {
              calls++;
              make_response(res, "ok");
              co_return;
            },
            authenticate);
        routes.add(
            "GET", "/files/*",
            [&](const request&, response& res) -> task<void> {
              calls++;
              make_response(res, "ok");
              co_return;
            },
            authenticate);
      } else {
        routes.add(
            "GET", "/static",
            [&](const request&, response& res) {
              calls++;
              make_response(res, "ok");
            },
            authenticate);
        routes.add(
            "GET", "/items/:id",
            [&](const request&, response& res, int) {
              calls++;
              make_response(res, "ok");
            },
            authenticate);
        routes.add(
            "GET", "/files/*",
            [&](const request&, response& res) {
              calls++;
              make_response(res, "ok");
            },
            authenticate);
      }
      routes.add("GET", "/public", [](const request&, response& res) {
        make_response(res, "public");
      });
      connection current(routes);
      for (const auto path : {"/static", "/items/42", "/files/a"}) {
        current.wire.clear();
        current.receive(std::string("GET ") + path +
                        " HTTP/1.1\r\nHost: localhost\r\n\r\n");
        DOBA_EXPECT(current.wire.starts_with(accepted ? "HTTP/1.1 200 "
                                                      : "HTTP/1.1 401 "));
        expect_responses(current.wire,
                         {{accepted ? 200 : 401, accepted ? "ok" : ""}});
        if (!accepted) {
          DOBA_EXPECT(
              current.wire.find("WWW-Authenticate: Custom realm=\"demo\"") !=
              std::string::npos);
        }
      }
      DOBA_EXPECT_EQUAL(checks, 3);
      DOBA_EXPECT_EQUAL(calls, accepted ? 3 : 0);
      current.wire.clear();
      current.receive("GET /public HTTP/1.1\r\nHost: localhost\r\n\r\n");
      expect_responses(current.wire, {{200, "public"}});
      DOBA_EXPECT_EQUAL(checks, 3);
      DOBA_EXPECT_EQUAL(current.closes, 0);
    }
  }
}

// +===========================================================================+
// | [>] engine orders authentication rejection after suspended  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine orders authentication rejection after suspended response") {
  namespace auth = martianlabs::doba::protocol::http::auth;
  router<request, response> routes;
  routes.add("GET", "/slow", [&](const request&, response& res) -> task<void> {
    co_await martianlabs::doba::common::yield();
    make_response(res, "slow");
  });
  int calls = 0;
  routes.add(
      "GET", "/private",
      [&](const request&, response&) -> task<void> {
        calls++;
        co_return;
      },
      [](const request&) -> auth::authentication_result {
        return {auth::authentication_status::kUnauthenticated, "Custom"};
      });
  connection current(routes);
  current.receive(
      "GET /slow HTTP/1.1\r\nHost: localhost\r\n\r\n"
      "GET /private HTTP/1.1\r\nHost: localhost\r\n\r\n");
  DOBA_EXPECT(current.wire.empty());
  current.turn();
  DOBA_EXPECT(current.wire.starts_with("HTTP/1.1 200 "));
  DOBA_EXPECT(current.wire.find("slowHTTP/1.1 401 ") != std::string::npos);
  DOBA_EXPECT_EQUAL(calls, 0);

  expect_responses(current.wire, {{200, "slow"}, {401, ""}});
}

// +===========================================================================+
// | [>] engine handles provider exceptions and invalid          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine handles provider exceptions and invalid challenges") {
  namespace auth = martianlabs::doba::protocol::http::auth;
  for (const bool asynchronous : {false, true}) {
    for (const auto challenge :
         {"", ", ,", "Custom\r\nInjected: yes", "Custom"}) {
      router<request, response> routes;
      auto authenticate =
          [challenge](const request&) -> auth::authentication_result {
        if (std::string_view(challenge) == "Custom") {
          throw std::runtime_error("validator failed");
        }
        return {auth::authentication_status::kUnauthenticated, challenge};
      };
      if (asynchronous) {
        routes.add(
            "GET", "/",
            [](const request&, response&) -> task<void> { co_return; },
            authenticate);
      } else {
        routes.add("GET", "/", [](const request&, response&) {}, authenticate);
      }
      connection current(routes);
      current.receive("GET / HTTP/1.1\r\nHost: localhost\r\n\r\n");
      DOBA_EXPECT(current.wire.starts_with("HTTP/1.1 500 "));
      expect_responses(current.wire, {{500, "Internal Server Error"}});
      DOBA_EXPECT_EQUAL(current.closes, 1);
      DOBA_EXPECT(current.wire.find("Injected:") == std::string::npos);
    }
  }
}

// +===========================================================================+
// | [>] engine maps custom rejection statuses and preserves     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine maps custom rejection statuses and preserves HEAD") {
  namespace auth = martianlabs::doba::protocol::http::auth;
  for (const auto status : {auth::authentication_status::kInvalidRequest,
                            auth::authentication_status::kForbidden}) {
    router<request, response> routes;
    routes.add(
        "HEAD", "/", [](const request&, response&) {},
        [status](const request&) -> auth::authentication_result {
          return {status, {}};
        });
    connection current(routes);
    current.receive("HEAD / HTTP/1.1\r\nHost: localhost\r\n\r\n");
    DOBA_EXPECT(current.wire.starts_with(
        status == auth::authentication_status::kInvalidRequest
            ? "HTTP/1.1 400 "
            : "HTTP/1.1 403 "));
    expect_head(
        current.wire,
        status == auth::authentication_status::kInvalidRequest ? 400 : 403, 0);
  }
}

// +===========================================================================+
// | [>] async handlers retain saved field and body views        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "async handlers retain saved field and body views across decoder reuse") {
  for (const bool pipeline : {false, true}) {
    router<request, response> routes;
    const char* original = nullptr;
    bool valid = true;
    routes.add(
        "POST", "/wait", [&](const request& req, response& res) -> task<void> {
          const auto host = req.get_host();
          const auto data = req.get_body_reader()->take_borrowed_raw(3);
          valid = data.has_value();
          original = host.data();
          co_await martianlabs::doba::common::yield();
          valid = valid && host == "original";
          valid = valid && req.get_host().data() == original;
          if (data) {
            valid = valid && std::string_view(
                                 reinterpret_cast<const char*>(data->data()),
                                 data->size()) == "abc";
          }
          make_response(res, host);
        });
    routes.add("GET", "/next", [](const request&, response& res) {
      make_response(res, "next");
    });
    connection current(routes);
    const std::string next = "GET /next HTTP/1.1\r\nHost: replacement\r\n\r\n";
    std::string original_rx = std::string(
                                  "POST /wait HTTP/1.1\r\nHost: "
                                  "original\r\nContent-Length: 3\r\n\r\nabc") +
                              (pipeline ? next : "");
    current.receive(original_rx);
    original_rx.assign(original_rx.size(), 'z');
    DOBA_EXPECT(current.needs.turn_requested);
    if (!pipeline) current.receive(next);
    DOBA_EXPECT(current.wire.empty());
    std::thread resumed([&]() { current.turn(); });
    resumed.join();
    DOBA_EXPECT(valid);
    DOBA_EXPECT(current.wire.find("original") != std::string::npos);
    expect_responses(current.wire, {{200, "original"}, {200, "next"}});
    DOBA_EXPECT_EQUAL(current.closes, 0);
  }
}

// +===========================================================================+
// | [>] async handlers own bytes before their first invocation  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("async handlers own bytes before their first invocation") {
  router<request, response> routes;
  const std::string input = "GET /now HTTP/1.1\r\nHost: a\r\n\r\n";
  bool owned = true;
  routes.add("GET", "/now",
             [&](const request& req, response& res) -> task<void> {
               owned = owned && !req.borrows_bytes() &&
                       req.get_method().data() != input.data();
               make_response(res, "now");
               co_return;
             });
  connection current(routes);
  for (int i = 0; i < 3; ++i) current.receive(input);
  DOBA_EXPECT(owned);
  DOBA_EXPECT_EQUAL(current.blocks.size(), 3U);
  DOBA_EXPECT_EQUAL(current.closes, 0);

  expect_responses(current.wire, {{200, "now"}, {200, "now"}, {200, "now"}});
}

// +===========================================================================+
// | [>] synchronous responses reuse engine storage and engines  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "synchronous responses reuse engine storage and engines remain "
    "independent") {
  router<request, response> routes;
  const std::string payload(128, 'x');
  routes.add("GET", "/sync", [&](const request&, response& res) {
    res.ok_200().set_header("Date", "fixed").set_body(payload);
  });
  connection first(routes), second(routes);
  const char* first_head = nullptr;
  const char* first_body = nullptr;
  bool stable = true;
  int sent = 0;
  first.value.set_on_send([&](std::string_view head, std::string_view body,
                              std::unique_ptr<reader>) {
    if (!sent) {
      first_head = head.data();
      first_body = body.data();
    } else {
      stable = stable && first_head == head.data() && first_body == body.data();
    }
    expect_responses(std::string(head) + std::string(body), {{200, payload}});
    stable = stable && body == payload;
    ++sent;
  });
  const std::string wire = "GET /sync HTTP/1.1\r\nHost: a\r\n\r\n";
  for (int i = 0; i < 3; ++i) first.receive(wire);
  bool independent = false;
  second.value.set_on_send([&](std::string_view head, std::string_view body,
                               std::unique_ptr<reader>) {
    expect_responses(std::string(head) + std::string(body), {{200, payload}});
    independent = head.data() != first_head && body.data() != first_body &&
                  body == payload;
  });
  second.receive(wire);
  DOBA_EXPECT(stable);
  DOBA_EXPECT(independent);
  DOBA_EXPECT_EQUAL(sent, 3);
}

// +===========================================================================+
// | [>] queued synchronous responses do not overwrite a         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "queued synchronous responses do not overwrite a pending async response") {
  router<request, response> routes;
  bool intact = false;
  routes.add("GET", "/wait", [&](const request&, response& res) -> task<void> {
    res.ok_200().set_header("X-Owner", "async").set_body("pending");
    co_await martianlabs::doba::common::yield();
    intact = res.get_header("X-Owner").second == "async";
  });
  routes.add("GET", "/sync", [](const request& req, response& res) {
    res.ok_200()
        .set_header("X-Owner", "sync")
        .set_body(req.get_query_parameter("id")->second);
  });
  connection current(routes);
  current.receive("GET /wait HTTP/1.1\r\nHost: a\r\n\r\n");
  current.receive("GET /sync?id=first HTTP/1.1\r\nHost: a\r\n\r\n");
  current.receive("GET /sync?id=second HTTP/1.1\r\nHost: a\r\n\r\n");
  DOBA_EXPECT(current.wire.empty());
  current.turn();
  DOBA_EXPECT(intact);
  const auto first = current.wire.find("\r\n\r\npending");
  const auto second = current.wire.find("\r\n\r\nfirst");
  const auto third = current.wire.find("\r\n\r\nsecond");
  DOBA_EXPECT(first != std::string::npos);
  DOBA_EXPECT(first < second && second < third);
  DOBA_EXPECT_EQUAL(current.closes, 0);

  expect_responses(current.wire,
                   {{200, "pending"}, {200, "first"}, {200, "second"}});
}
