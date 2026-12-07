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

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "../../../../helpers/tool_response.h"
#include "http_server.h"
#include "test_helper.h"

namespace {
using namespace martianlabs::doba;
using namespace protocol::http;
using namespace protocol::http::v11;
// +===========================================================================+
// | [>] trace                                                      ( struct ) |
// +---------------------------------------------------------------------------+
struct trace {
  std::vector<int>& events;
  int id;
  template <typename Next>
  void operator()(const request&, response& res, Next next) const {
    events.push_back(id);
    next();
    events.push_back(-id);
    res.set_header("X-Trace-" + std::to_string(id), "after");
  }
};
// +===========================================================================+
// | [>] async_trace                                                ( struct ) |
// +---------------------------------------------------------------------------+
struct async_trace {
  std::vector<int>& events;
  int id;
  template <typename Next>
  common::task<> operator()(const request&, response& res, Next next) const {
    events.push_back(id);
    co_await common::yield();
    co_await next();
    events.push_back(-id);
    res.set_header("X-Trace-" + std::to_string(id), "after");
  }
};
// +===========================================================================+
// | [>] stop                                                       ( struct ) |
// +---------------------------------------------------------------------------+
struct stop {
  template <typename Next>
  void operator()(const request&, response& res, Next) const {
    res.forbidden_403();
  }
};
// +===========================================================================+
// | [>] stop_async                                                 ( struct ) |
// +---------------------------------------------------------------------------+
struct stop_async {
  template <typename Next>
  common::task<> operator()(const request&, response& res, Next) const {
    res.forbidden_403();
    co_return;
  }
};
// +===========================================================================+
// | [>] twice                                                      ( struct ) |
// +---------------------------------------------------------------------------+
struct twice {
  template <typename Next>
  void operator()(const request&, response&, Next next) const {
    next();
    next();
  }
};
// +===========================================================================+
// | [>] recover                                                    ( struct ) |
// +---------------------------------------------------------------------------+
struct recover {
  int& caught;
  template <typename Next>
  common::task<> operator()(const request&, response& res, Next next) const {
    try {
      co_await next();
    } catch (const std::runtime_error&) {
      ++caught;
      res.ok_200().set_body("recovered");
    }
  }
};
// +===========================================================================+
// | [>] twice_async                                                ( struct ) |
// +---------------------------------------------------------------------------+
struct twice_async {
  template <typename Next>
  common::task<> operator()(const request&, response&, Next next) const {
    co_await next();
    co_await next();
  }
};

// +===========================================================================+
// | [>] policy_steps                                               ( struct ) |
// +---------------------------------------------------------------------------+
struct policy_steps {
  unsigned& entered;
  unsigned& steps;
  bool& released;
  template <typename Next>
  common::task<> operator()(const request&, response&, Next next) const {
    ++entered;
    for (unsigned i = 0; i < 4; ++i) {
      ++steps;
      co_await common::yield();
    }
    while (!released) {
      ++steps;
      co_await common::yield();
    }
    co_await next();
  }
};
// +===========================================================================+
// | [>] run_request                                              ( function ) |
// +---------------------------------------------------------------------------+
template <typename Router>
std::string run_request(Router& routes, std::string_view bytes,
                        policies configuration = {}) {
  engine<request, response, Router> server(configuration, routes);
  std::string wire;
  server.set_on_send([&](std::string_view head, std::string_view body,
                         std::unique_ptr<common::reader> source) {
    wire.append(head);
    wire.append(body);
    if (source) {
      source->read_all(wire);
      tests::tools::require(source->eof() && !source->failed(),
                            "Middleware response reader did not complete");
    }
  });
  server.set_on_close([] {});
  auto pending = server.on_bytes_received(bytes);
  for (int i = 0; i != 100 &&
                  (pending.turn_requested || pending.turn_after_output_drained);
       ++i)
    pending = server.on_processing_turn(true);
  tests::tools::require(
      !pending.turn_requested && !pending.turn_after_output_drained,
      "Middleware fixture exceeded processing-turn bound");
  return wire;
}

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
// +===========================================================================+
// | [>] expect_wire                                              ( function ) |
// +---------------------------------------------------------------------------+
tests::tools::wire_response expect_wire(
    std::string_view wire, int status,
    std::optional<std::string_view> body = {}) {
  wire_stream stream{wire};
  auto parsed = tests::tools::response(stream, true);
  tests::tools::require(parsed.status == status,
                        "Wrong middleware response status");
  if (body)
    tests::tools::require(parsed.body == *body,
                          "Wrong middleware response body");
  tests::tools::require(stream.remaining.empty(),
                        "Extra middleware response bytes");
  return parsed;
}
constexpr auto get = "GET /x/42 HTTP/1.1\r\nHost: a\r\n\r\n";
// +===========================================================================+
// | [>] controller                                                 ( struct ) |
// +---------------------------------------------------------------------------+
struct controller {
  std::vector<int>& events;
  // +=========================================================================+
  // | [>] register_routes                                          ( public ) |
  // +-------------------------------------------------------------------------+
  template <typename Routes>
  void register_routes(Routes& routes) {
    routes.add("GET", "/x/:id", &controller::handle,
               middleware_chain{trace{events, 3}, trace{events, 4}});
  }
  // +=========================================================================+
  // | [>] handle                                                   ( public ) |
  // +-------------------------------------------------------------------------+
  void handle(const request&, response& res, int id) {
    events.push_back(id);
    res.ok_200();
  }
};
}  // namespace

// +===========================================================================+
// | [>] static global and route middleware wrap typed           ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static global and route middleware wrap typed controller handlers") {
  std::vector<int> events;
  using chain = middleware_chain<trace, trace>;
  router<request, response, chain> routes(
      chain{trace{events, 1}, trace{events, 2}});
  routes.add_controller<controller>(events);
  const auto wire = run_request(routes, get);
  const auto parsed = expect_wire(wire, 200);
  for (const auto name : {"x-trace-1", "x-trace-2", "x-trace-3", "x-trace-4"}) {
    DOBA_EXPECT(parsed.headers.contains(name));
    DOBA_EXPECT_EQUAL(parsed.headers.at(name), "after");
  }
  DOBA_EXPECT(events == (std::vector<int>{1, 2, 3, 4, 42, -4, -3, -2, -1}));
}

// +===========================================================================+
// | [>] middleware short circuit skips authentication and the   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("middleware short circuit skips authentication and the handler") {
  router<request, response> routes;
  int calls = 0;
  std::vector<int> events;
  routes.add(
      "GET", "/x/:id", [&calls](const request&, response&, int) { ++calls; },
      middleware_chain{trace{events, 1}, stop{}, trace{events, 2}},
      [&calls](const request&) {
        ++calls;
        return auth::authentication_result{};
      });
  expect_wire(run_request(routes, get), 403);
  DOBA_EXPECT(events == (std::vector<int>{1, -1}));
  DOBA_EXPECT_EQUAL(calls, 0);
}

// +===========================================================================+
// | [>] asynchronous short circuit does not start the           ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("asynchronous short circuit does not start the downstream handler") {
  int calls = 0;
  std::vector<int> events;
  router<request, response> routes;
  routes.add(
      "GET", "/x/42", [&calls](const request&, response&) { ++calls; },
      middleware_chain{async_trace{events, 1}, stop_async{},
                       async_trace{events, 2}});
  expect_wire(run_request(routes, get), 403);
  DOBA_EXPECT(events == (std::vector<int>{1, -1}));
  DOBA_EXPECT_EQUAL(calls, 0);
}

// +===========================================================================+
// | [>] global middleware wraps missing and method rejected     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("global middleware wraps missing and method rejected routes") {
  std::vector<int> events;
  router<request, response, middleware_chain<trace, trace>> routes(
      middleware_chain{trace{events, 1}, trace{events, 2}});
  routes.add("POST", "/x/42",
             [](const request&, response& res) { res.ok_200(); });
  expect_wire(run_request(routes, get), 405);
  expect_wire(run_request(routes, "GET /missing HTTP/1.1\r\nHost: a\r\n\r\n"),
              404);
  DOBA_EXPECT(events == (std::vector<int>{1, 2, -2, -1, 1, 2, -2, -1}));
}

// +===========================================================================+
// | [>] continuations reject double execution without invoking  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("continuations reject double execution without invoking twice") {
  router<request, response> routes;
  int calls = 0;
  routes.add(
      "GET", "/x/42",
      [&calls](const request&, response& res) {
        ++calls;
        res.ok_200();
      },
      middleware_chain{twice{}});
  expect_wire(run_request(routes, get), 500);
  DOBA_EXPECT_EQUAL(calls, 1);
}

// +===========================================================================+
// | [>] async global and route chains preserve suspension and   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "async global and route chains preserve suspension and parameter "
    "lifetime") {
  std::vector<int> events;
  router<request, response, middleware_chain<async_trace, async_trace>> routes(
      middleware_chain{async_trace{events, 1}, async_trace{events, 2}});
  routes.add(
      "GET", "/x/:id",
      [&events](const request&, response& res, int id) -> common::task<> {
        co_await common::yield();
        events.push_back(id);
        res.ok_200().set_body(id);
      },
      middleware_chain{async_trace{events, 3}, async_trace{events, 4}});
  const auto wire = run_request(routes, get);
  const auto parsed = expect_wire(wire, 200, "42");
  for (const auto name : {"x-trace-1", "x-trace-2", "x-trace-3", "x-trace-4"}) {
    DOBA_EXPECT(parsed.headers.contains(name));
    DOBA_EXPECT_EQUAL(parsed.headers.at(name), "after");
  }
  DOBA_EXPECT(events == (std::vector<int>{1, 2, 3, 4, 42, -4, -3, -2, -1}));
}

// +===========================================================================+
// | [>] an async chain can wrap a synchronous handler           ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("an async chain can wrap a synchronous handler") {
  std::vector<int> events;
  router<request, response> routes;
  routes.add(
      "GET", "/x/:id",
      [&events](const request&, response& res, int id) {
        events.push_back(id);
        res.ok_200();
      },
      middleware_chain{async_trace{events, 1}, async_trace{events, 2}});
  expect_wire(run_request(routes, get), 200);
  DOBA_EXPECT(events == (std::vector<int>{1, 2, 42, -2, -1}));
}

// +===========================================================================+
// | [>] route middleware observes authentication rejection      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("route middleware observes authentication rejection exactly once") {
  std::vector<int> events;
  router<request, response> routes;
  routes.add(
      "GET", "/x/42",
      [&events](const request&, response&) { events.push_back(99); },
      middleware_chain{trace{events, 1}, trace{events, 2}},
      [&events](const request&) {
        events.push_back(5);
        return auth::authentication_result{
            auth::authentication_status::kForbidden, {}};
      });
  expect_wire(run_request(routes, get), 403);
  DOBA_EXPECT(events == (std::vector<int>{1, 2, 5, -2, -1}));
}

// +===========================================================================+
// | [>] async middleware catches downstream exceptions after    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("async middleware catches downstream exceptions after suspension") {
  int caught = 0;
  int calls = 0;
  router<request, response> routes;
  routes.add(
      "GET", "/x/*",
      [&](const request&, response&) -> common::task<> {
        co_await common::yield();
        ++calls;
        throw std::runtime_error("handler");
      },
      middleware_chain{recover{caught}});
  expect_wire(run_request(routes, get), 200, "recovered");
  DOBA_EXPECT_EQUAL(caught, 1);
  DOBA_EXPECT_EQUAL(calls, 1);
}

// +===========================================================================+
// | [>] async continuations reject a second call after          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("async continuations reject a second call after suspension") {
  int calls = 0;
  router<request, response> routes;
  routes.add(
      "GET", "/x/42",
      [&calls](const request&, response& res) -> common::task<> {
        co_await common::yield();
        ++calls;
        res.ok_200();
      },
      middleware_chain{twice_async{}});
  expect_wire(run_request(routes, get), 500);
  DOBA_EXPECT_EQUAL(calls, 1);
}

// +===========================================================================+
// | [>] middleware suspension respects pending limits and       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "middleware suspension respects pending limits and processing turns") {
  constexpr unsigned requests = 6;
  std::string pipeline;
  for (unsigned id = 0; id < requests; ++id)
    pipeline += "GET /x/" + std::to_string(id) + " HTTP/1.1\r\nHost: a\r\n\r\n";
  for (const bool check_admission : {true, false}) {
    for (const std::size_t limit : {1U, 2U, 3U}) {
      unsigned entered = 0, steps = 0, handled = 0;
      bool released = !check_admission;
      using chain = middleware_chain<policy_steps>;
      router<request, response, chain> routes(
          chain{policy_steps{entered, steps, released}});
      routes.add("GET", "/x/:id", [&](const request&, response& res, int id) {
        ++handled;
        res.ok_200().set_body(id);
      });
      policies configuration;
      configuration.max_pending_requests = check_admission ? limit : requests;
      configuration.max_task_steps_per_turn = check_admission ? 64 : limit;
      engine<request, response, decltype(routes)> server(configuration, routes);
      std::string wire;
      unsigned closes = 0;
      server.set_on_send([&](std::string_view head, std::string_view body,
                             std::unique_ptr<common::reader> source) {
        wire.append(head).append(body);
        if (source) {
          source->read_all(wire);
          tests::tools::require(source->eof() && !source->failed(),
                                "Policy response reader did not complete");
        }
      });
      server.set_on_close([&] { ++closes; });
      auto pending = server.on_bytes_received(pipeline);
      if (check_admission) {
        DOBA_EXPECT_EQUAL(entered, limit);
        DOBA_EXPECT_EQUAL(handled, 0u);
        DOBA_EXPECT(wire.empty());
        for (unsigned turn = 0; turn < 3; ++turn) {
          pending = server.on_processing_turn(true);
          DOBA_EXPECT_EQUAL(entered, limit);
          DOBA_EXPECT_EQUAL(handled, 0u);
          DOBA_EXPECT(wire.empty());
        }
        released = true;
      } else {
        DOBA_EXPECT(steps <= limit);
      }
      for (unsigned turn = 0; turn < 256 && (pending.turn_requested ||
                                             pending.turn_after_output_drained);
           ++turn) {
        const auto before = steps;
        pending = server.on_processing_turn(true);
        if (!check_admission) DOBA_EXPECT(steps - before <= limit);
      }
      DOBA_EXPECT_EQUAL(entered, requests);
      DOBA_EXPECT_EQUAL(handled, requests);
      DOBA_EXPECT_EQUAL(closes, 0u);
      DOBA_EXPECT(!pending.turn_requested);
      DOBA_EXPECT(!pending.turn_at);
      DOBA_EXPECT(!pending.turn_after_output_drained);
      if (!check_admission) DOBA_EXPECT_EQUAL(steps, requests * 4);
      wire_stream stream{wire};
      for (unsigned id = 0; id < requests; ++id) {
        const auto parsed = tests::tools::response(stream, true);
        DOBA_EXPECT_EQUAL(parsed.status, 200);
        DOBA_EXPECT_EQUAL(parsed.body, std::to_string(id));
      }
      DOBA_EXPECT(stream.remaining.empty());
    }
  }
}

// +===========================================================================+
// | [>] async middleware preserves borrowed and owning string   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "async middleware preserves borrowed and owning string route arguments") {
  std::vector<int> events;
  router<request, response> routes;
  routes.add(
      "GET", "/borrow/:name",
      [](const request&, response& res,
         const std::string& name) -> common::task<> {
        co_await common::yield();
        res.ok_200().set_body(name);
      },
      middleware_chain{async_trace{events, 1}, async_trace{events, 2}});
  routes.add(
      "GET", "/own/:name",
      [](const request&, response& res, std::string name) -> common::task<> {
        co_await common::yield();
        res.ok_200().set_body(name);
      },
      middleware_chain{async_trace{events, 1}, async_trace{events, 2}});
  for (const auto& path : {"/borrow/example", "/own/example"}) {
    const auto wire = run_request(
        routes, std::string("GET ") + path + " HTTP/1.1\r\nHost: a\r\n\r\n");
    expect_wire(wire, 200, "example");
  }
  DOBA_EXPECT(events == (std::vector<int>{1, 2, -2, -1, 1, 2, -2, -1}));
}

// +===========================================================================+
// | [>] async global middleware wraps direct async sync and     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("async global middleware wraps direct async sync and denied routes") {
  std::vector<int> events;
  router<request, response, middleware_chain<async_trace>> routes(
      middleware_chain{async_trace{events, 1}});
  routes.add("GET", "/async",
             [&](const request&, response& res) -> common::task<> {
               events.push_back(2);
               co_await common::yield();
               res.ok_200().set_body("async");
             });
  routes.add("GET", "/sync", [&](const request&, response& res) {
    events.push_back(3);
    res.ok_200().set_body("sync");
  });
  routes.add(
      "GET", "/denied",
      [&](const request&, response&) -> common::task<> {
        events.push_back(99);
        co_return;
      },
      [&](const request&) {
        events.push_back(4);
        return auth::authentication_result{
            auth::authentication_status::kForbidden, {}};
      });
  for (const auto path : {"/async", "/sync", "/denied"}) {
    events.clear();
    const bool denied = std::string_view(path) == "/denied";
    const bool asynchronous = std::string_view(path) == "/async";
    auto parsed =
        expect_wire(run_request(routes, std::string("GET ") + path +
                                            " HTTP/1.1\r\nHost: local\r\n\r\n"),
                    denied ? 403 : 200,
                    denied         ? ""
                    : asynchronous ? "async"
                                   : "sync");
    DOBA_EXPECT_EQUAL(parsed.headers.at("x-trace-1"), "after");
    DOBA_EXPECT(events == (std::vector<int>{1,
                                            denied         ? 4
                                            : asynchronous ? 2
                                                           : 3,
                                            -1}));
  }
}
