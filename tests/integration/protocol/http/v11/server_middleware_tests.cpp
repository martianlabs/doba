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

#include <atomic>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

#include "../../../../helpers/tool_response.h"
#include "http_server.h"
#include "http_test_helper.h"
#include "tcpip_client.h"
#include "test_helper.h"

namespace {
using namespace martianlabs::doba;
using namespace protocol::http;
using namespace protocol::http::v11;
using namespace tests::integration;
// +===========================================================================+
// | [>] count_requests                                             ( struct ) |
// +---------------------------------------------------------------------------+
struct count_requests {
  std::atomic<unsigned>& entered;
  std::atomic<unsigned>& exited;
  std::string_view header{"X-Middleware"};
  template <typename Next>
  common::task<> operator()(const request&, response& res, Next next) const {
    ++entered;
    co_await common::yield();
    co_await next();
    res.set_header(header, "yes");
    ++exited;
  }
};
// +===========================================================================+
// | [>] retained_request                                           ( struct ) |
// +---------------------------------------------------------------------------+
struct retained_request {
  std::atomic<int>& active;
  std::atomic<unsigned>& entered;
  std::atomic<unsigned>& after;
  template <typename Next>
  common::task<> operator()(const request&, response&, Next next) const {
    // +=======================================================================+
    // | [>] guard                                                  ( struct ) |
    // +-----------------------------------------------------------------------+
    struct guard {
      std::atomic<int>& value;
      explicit guard(std::atomic<int>& counter) : value(counter) { ++value; }
      // +=====================================================================+
      // | [>] guard                                                ( public ) |
      // +---------------------------------------------------------------------+
      ~guard() { --value; }
    } retained(active);
    ++entered;
    co_await common::sleep_for(std::chrono::hours(1));
    co_await next();
    ++after;
  }
};
}  // namespace

// +===========================================================================+
// | [>] HTTP middleware supports concurrent clients and         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "HTTP middleware supports concurrent clients and ordered pipelined "
    "responses") {
  std::atomic<unsigned> entered{0}, exited{0}, entered_second{0},
      exited_second{0};
  using chain = middleware_chain<count_requests, count_requests>;
  using routes = router<request, response, chain>;
  tcpip_client probe;
  const auto port = probe.find_available_port();
  DOBA_EXPECT(port != 0);
  http_server<request, response, routes> server(
      {.worker_count = 2, .ip = "127.0.0.1", .port = std::to_string(port)}, {},
      chain{count_requests{entered, exited},
            count_requests{entered_second, exited_second,
                           "X-Middleware-Second"}});
  server.add_route("GET", "/x/:id",
                   [](const request&, response& res, int id) -> common::task<> {
                     if (id == 1)
                       co_await common::sleep_for(std::chrono::milliseconds(5));
                     res.ok_200().set_body(id);
                   });
  server.start();
  std::atomic<unsigned> successful{0};
  {
    std::vector<std::jthread> clients;
    for (int i = 0; i != 4; ++i)
      clients.emplace_back([&] {
        tcpip_client client;
        if (!client.connect(port) ||
            !client.send_all(
                "GET /x/1 HTTP/1.1\r\nHost: a\r\n\r\n"
                "GET /x/2 HTTP/1.1\r\nHost: a\r\nConnection: close\r\n\r\n"))
          return;

        // Bounded EOF proves completion; parse each reply from one retained
        // buffer.
        const auto wire = client.receive_until_close(65536);
        if (!wire) return;
        // +===================================================================+
        // | [>] stream                                             ( struct ) |
        // +-------------------------------------------------------------------+
        struct stream {
          std::string_view remaining;
          // +=================================================================+
          // | [>] receive                                          ( public ) |
          // +-----------------------------------------------------------------+
          std::string receive(std::size_t count) {
            const auto part = remaining.substr(0, count);
            remaining.remove_prefix(part.size());
            return std::string(part);
          }
        } input{*wire};
        try {
          for (const auto body : {"1", "2"}) {
            const auto parsed = tests::tools::response(input, true);
            if (parsed.status != 200 || parsed.body != body ||
                !parsed.headers.contains("x-middleware") ||
                parsed.headers.at("x-middleware") != "yes" ||
                !parsed.headers.contains("x-middleware-second") ||
                parsed.headers.at("x-middleware-second") != "yes")
              return;
          }
          if (!input.remaining.empty()) return;
          ++successful;
        } catch (const std::runtime_error&) {
          return;
        }
      });
  }
  server.stop();
  DOBA_EXPECT_EQUAL(successful.load(), 4u);
  DOBA_EXPECT_EQUAL(entered.load(), 8u);
  DOBA_EXPECT_EQUAL(exited.load(), 8u);
  DOBA_EXPECT_EQUAL(entered_second.load(), 8u);
  DOBA_EXPECT_EQUAL(exited_second.load(), 8u);
}

// +===========================================================================+
// | [>] stopping HTTP destroys suspended middleware and skips   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("stopping HTTP destroys suspended middleware and skips after code") {
  for (const bool disconnect_first : {false, true}) {
    test_helper::set_context(disconnect_first ? "client disconnect"
                                              : "server stop");
    std::atomic<int> active{0};
    std::atomic<unsigned> entered{0}, after{0}, handled{0};
    tcpip_client client;
    const auto port = client.find_available_port();
    DOBA_EXPECT(port != 0);
    http_server<> server(
        {.worker_count = 1, .ip = "127.0.0.1", .port = std::to_string(port)});
    server.add_route(
        "GET", "/",
        [&](const request&, response& res) {
          ++handled;
          res.ok_200();
        },
        middleware_chain{retained_request{active, entered, after}});
    server.start();
    DOBA_EXPECT(client.connect(port));
    DOBA_EXPECT(client.send_all("GET / HTTP/1.1\r\nHost: a\r\n\r\n"));
    const auto deadline =
        std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!entered.load() && std::chrono::steady_clock::now() < deadline)
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    DOBA_EXPECT_EQUAL(entered.load(), 1u);
    DOBA_EXPECT_EQUAL(active.load(), 1);
    if (disconnect_first) {
      client.close();
      const auto released_by =
          std::chrono::steady_clock::now() + std::chrono::seconds(3);
      while (active.load() && std::chrono::steady_clock::now() < released_by)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
      DOBA_EXPECT_EQUAL(active.load(), 0);
      server.stop();
    } else {
      // Keep the client connected so stop itself must cancel the suspended
      // frame.
      server.stop();
      const auto eof = client.receive_until_close(256);
      DOBA_EXPECT(eof.has_value());
      DOBA_EXPECT(eof->empty());
    }
    DOBA_EXPECT_EQUAL(active.load(), 0);
    DOBA_EXPECT_EQUAL(after.load(), 0u);
    DOBA_EXPECT_EQUAL(handled.load(), 0u);
  }
}
