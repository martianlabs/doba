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

#include "http_server.h"
#include "http_test_helper.h"
#include "tcpip_client.h"
#include "test_helper.h"

namespace {
using namespace martianlabs::doba;
using namespace protocol::http;
using namespace protocol::http::v11;
using namespace tests::integration;
struct count_requests {
  std::atomic<unsigned>& entered;
  std::atomic<unsigned>& exited;
  template <typename Next>
  common::task<> operator()(const request&, response& res, Next next) const {
    ++entered;
    co_await common::yield();
    co_await next();
    res.set_header("X-Middleware", "yes");
    ++exited;
  }
};
struct retained_request {
  std::atomic<int>& active;
  std::atomic<unsigned>& entered;
  std::atomic<unsigned>& after;
  template <typename Next>
  common::task<> operator()(const request&, response&, Next next) const {
    struct guard {
      std::atomic<int>& value;
      explicit guard(std::atomic<int>& counter) : value(counter) { ++value; }
      ~guard() { --value; }
    } retained(active);
    ++entered;
    co_await common::sleep_for(std::chrono::hours(1));
    co_await next();
    ++after;
  }
};
}  // namespace

DOBA_TEST(
    "HTTP middleware supports concurrent clients and ordered pipelined "
    "responses") {
  std::atomic<unsigned> entered{0}, exited{0};
  using chain = middleware_chain<count_requests>;
  using routes = router<request, response, chain>;
  tcpip_client probe;
  const auto port = probe.find_available_port();
  DOBA_EXPECT(port != 0);
  http_server<request, response, routes> server(
      {.worker_count = 2, .ip = "127.0.0.1", .port = std::to_string(port)}, {},
      chain{count_requests{entered, exited}});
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
        // Read both responses in one retained buffer: the second can arrive in
        // the same receive operation as the first.
        std::string wire;
        for (;;) {
          const auto chunk = client.receive_some(4096);
          if (!chunk || chunk->empty()) break;
          wire.append(*chunk);
        }
        const auto first = wire.find("\r\n\r\n1");
        const auto second = wire.find("\r\n\r\n2");
        if (first != std::string::npos && second != std::string::npos &&
            second > first &&
            wire.find("X-Middleware: yes") != std::string::npos)
          ++successful;
      });
  }
  server.stop();
  DOBA_EXPECT_EQUAL(successful.load(), 4u);
  DOBA_EXPECT_EQUAL(entered.load(), 8u);
  DOBA_EXPECT_EQUAL(exited.load(), 8u);
}

DOBA_TEST("stopping HTTP destroys suspended middleware and skips after code") {
  std::atomic<int> active{0};
  std::atomic<unsigned> entered{0}, after{0};
  tcpip_client client;
  const auto port = client.find_available_port();
  DOBA_EXPECT(port != 0);
  http_server<> server(
      {.worker_count = 1, .ip = "127.0.0.1", .port = std::to_string(port)});
  server.add_route(
      "GET", "/", [](const request&, response& res) { res.ok_200(); },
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
  client.close();
  server.stop();
  DOBA_EXPECT_EQUAL(active.load(), 0);
  DOBA_EXPECT_EQUAL(after.load(), 0u);
}
