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

#include "http_server.h"
#include "test_helper.h"

namespace {
using namespace martianlabs::doba;
using namespace protocol::http;
using namespace protocol::http::v11;
struct trace {
  std::vector<int>& events;
  int id;
  template <typename Next>
  void operator()(const request&, response&, Next next) const {
    events.push_back(id);
    next();
    events.push_back(-id);
  }
};
struct async_trace {
  std::vector<int>& events;
  int id;
  template <typename Next>
  common::task<> operator()(const request&, response&, Next next) const {
    events.push_back(id);
    co_await common::yield();
    co_await next();
    events.push_back(-id);
  }
};
struct stop {
  template <typename Next>
  void operator()(const request&, response& res, Next) const {
    res.forbidden_403();
  }
};
struct stop_async {
  template <typename Next>
  common::task<> operator()(const request&, response& res, Next) const {
    res.forbidden_403();
    co_return;
  }
};
struct twice {
  template <typename Next>
  void operator()(const request&, response&, Next next) const {
    next();
    next();
  }
};
struct recover {
  template <typename Next>
  common::task<> operator()(const request&, response& res, Next next) const {
    try {
      co_await next();
    } catch (const std::runtime_error&) {
      res.ok_200().set_body("recovered");
    }
  }
};
struct twice_async {
  template <typename Next>
  common::task<> operator()(const request&, response&, Next next) const {
    co_await next();
    co_await next();
  }
};
template <typename Router>
std::string run_request(Router& routes, std::string_view bytes,
                        policies configuration = {}) {
  engine<request, response, Router> server(configuration, routes);
  std::string wire;
  server.set_on_send([&](std::string_view head, std::string_view body,
                         std::unique_ptr<common::reader> source) {
    wire.append(head);
    wire.append(body);
    if (source) source->read_all(wire);
  });
  server.set_on_close([] {});
  auto pending = server.on_bytes_received(bytes);
  for (int i = 0; i != 100 &&
                  (pending.turn_requested || pending.turn_after_output_drained);
       ++i)
    pending = server.on_processing_turn(true);
  return wire;
}
constexpr auto get = "GET /x/42 HTTP/1.1\r\nHost: a\r\n\r\n";
struct controller {
  std::vector<int>& events;
  template <typename Routes>
  void register_routes(Routes& routes) {
    routes.add("GET", "/x/:id", &controller::handle,
               middleware_chain{trace{events, 2}});
  }
  void handle(const request&, response& res, int id) {
    events.push_back(id);
    res.ok_200();
  }
};
}  // namespace

DOBA_TEST("static global and route middleware wrap typed controller handlers") {
  std::vector<int> events;
  using chain = middleware_chain<trace>;
  router<request, response, chain> routes(chain{trace{events, 1}});
  routes.add_controller<controller>(events);
  const auto wire = run_request(routes, get);
  DOBA_EXPECT(wire.find("200 OK") != std::string::npos);
  DOBA_EXPECT(events == (std::vector<int>{1, 2, 42, -2, -1}));
}

DOBA_TEST("middleware short circuit skips authentication and the handler") {
  router<request, response> routes;
  int calls = 0;
  routes.add(
      "GET", "/x/:id", [&calls](const request&, response&, int) { ++calls; },
      middleware_chain{stop{}},
      [&calls](const request&) {
        ++calls;
        return auth::authentication_result{};
      });
  DOBA_EXPECT(run_request(routes, get).find("403 Forbidden") !=
              std::string::npos);
  DOBA_EXPECT_EQUAL(calls, 0);
}

DOBA_TEST("asynchronous short circuit does not start the downstream handler") {
  int calls = 0;
  router<request, response> routes;
  routes.add(
      "GET", "/x/42", [&calls](const request&, response&) { ++calls; },
      middleware_chain{stop_async{}});
  DOBA_EXPECT(run_request(routes, get).find("403 Forbidden") !=
              std::string::npos);
  DOBA_EXPECT_EQUAL(calls, 0);
}

DOBA_TEST("global middleware wraps missing and method rejected routes") {
  std::vector<int> events;
  router<request, response, middleware_chain<trace>> routes(
      middleware_chain{trace{events, 1}});
  routes.add("POST", "/x/42",
             [](const request&, response& res) { res.ok_200(); });
  DOBA_EXPECT(run_request(routes, get).find("405 Method Not Allowed") !=
              std::string::npos);
  DOBA_EXPECT(run_request(routes, "GET /missing HTTP/1.1\r\nHost: a\r\n\r\n")
                  .find("404 Not Found") != std::string::npos);
  DOBA_EXPECT(events == (std::vector<int>{1, -1, 1, -1}));
}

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
  DOBA_EXPECT(run_request(routes, get).find("500 Internal Server Error") !=
              std::string::npos);
  DOBA_EXPECT_EQUAL(calls, 1);
}

DOBA_TEST(
    "async global and route chains preserve suspension and parameter "
    "lifetime") {
  std::vector<int> events;
  router<request, response, middleware_chain<async_trace>> routes(
      middleware_chain{async_trace{events, 1}});
  routes.add(
      "GET", "/x/:id",
      [&events](const request&, response& res, int id) -> common::task<> {
        co_await common::yield();
        events.push_back(id);
        res.ok_200().set_body(id);
      },
      middleware_chain{async_trace{events, 2}});
  const auto wire = run_request(routes, get);
  DOBA_EXPECT(wire.find("200 OK") != std::string::npos);
  DOBA_EXPECT(wire.ends_with("42"));
  DOBA_EXPECT(events == (std::vector<int>{1, 2, 42, -2, -1}));
}

DOBA_TEST("an async chain can wrap a synchronous handler") {
  std::vector<int> events;
  router<request, response> routes;
  routes.add(
      "GET", "/x/:id",
      [&events](const request&, response& res, int id) {
        events.push_back(id);
        res.ok_200();
      },
      middleware_chain{async_trace{events, 1}});
  DOBA_EXPECT(run_request(routes, get).find("200 OK") != std::string::npos);
  DOBA_EXPECT(events == (std::vector<int>{1, 42, -1}));
}

DOBA_TEST("route middleware observes authentication rejection exactly once") {
  std::vector<int> events;
  router<request, response> routes;
  routes.add(
      "GET", "/x/42",
      [&events](const request&, response&) { events.push_back(99); },
      middleware_chain{trace{events, 1}},
      [&events](const request&) {
        events.push_back(2);
        return auth::authentication_result{
            auth::authentication_status::kForbidden, {}};
      });
  DOBA_EXPECT(run_request(routes, get).find("403 Forbidden") !=
              std::string::npos);
  DOBA_EXPECT(events == (std::vector<int>{1, 2, -1}));
}

DOBA_TEST("async middleware catches downstream exceptions after suspension") {
  router<request, response> routes;
  routes.add(
      "GET", "/x/*",
      [](const request&, response&) -> common::task<> {
        co_await common::yield();
        throw std::runtime_error("handler");
      },
      middleware_chain{recover{}});
  DOBA_EXPECT(run_request(routes, get).ends_with("recovered"));
}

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
  DOBA_EXPECT(run_request(routes, get).find("500 Internal Server Error") !=
              std::string::npos);
  DOBA_EXPECT_EQUAL(calls, 1);
}

DOBA_TEST(
    "middleware suspension respects pending limits and processing turns") {
  std::vector<int> events;
  router<request, response, middleware_chain<async_trace>> routes(
      middleware_chain{async_trace{events, 1}});
  routes.add("GET", "/x/42", [](const request&, response& res) {
    res.ok_200().set_body("done");
  });
  policies configuration;
  configuration.max_pending_requests = 2;
  configuration.max_task_steps_per_turn = 2;
  std::string pipeline;
  for (int i = 0; i < 6; ++i) pipeline += get;
  const auto wire = run_request(routes, pipeline, configuration);
  std::size_t count = 0;
  for (auto at = wire.find("200 OK"); at != std::string::npos;
       at = wire.find("200 OK", at + 1))
    ++count;
  DOBA_EXPECT_EQUAL(count, 6u);
  DOBA_EXPECT_EQUAL(events.size(), 12u);
}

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
      middleware_chain{async_trace{events, 1}});
  routes.add(
      "GET", "/own/:name",
      [](const request&, response& res, std::string name) -> common::task<> {
        co_await common::yield();
        res.ok_200().set_body(name);
      },
      middleware_chain{async_trace{events, 1}});
  for (const auto& path : {"/borrow/example", "/own/example"}) {
    const auto wire = run_request(
        routes, std::string("GET ") + path + " HTTP/1.1\r\nHost: a\r\n\r\n");
    DOBA_EXPECT(wire.ends_with("example"));
  }
}
