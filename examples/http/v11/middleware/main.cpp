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

#include <charconv>
#include <iostream>
#include <string>
#include <string_view>

#include "http_server.h"

using namespace martianlabs::doba;
using namespace protocol::http;
using protocol::http::v11::request;
using protocol::http::v11::response;

// docs:begin header-middleware
// +===========================================================================+
// | [>] response_header                                            ( struct ) |
// +---------------------------------------------------------------------------+
struct response_header {
  std::string value;
  template <typename Next>
  void operator()(const request&, response& res, Next next) const {
    next();
    res.set_header("X-Middleware", value);
  }
};
// docs:end header-middleware
// +===========================================================================+
// | [>] response_header_async                                      ( struct ) |
// +---------------------------------------------------------------------------+
struct response_header_async {
  std::string value;
  template <typename Next>
  common::task<> operator()(const request&, response& res, Next next) const {
    co_await next();
    res.set_header("X-Middleware", value);
  }
};

// +===========================================================================+
// | [>] run                                                      ( function ) |
// +---------------------------------------------------------------------------+
template <typename Middleware>
void run(unsigned port, Middleware middleware) {
  using chain = middleware_chain<Middleware>;
  using routes = router<request, response, chain>;
  http_server<request, response, routes> app(
      {.worker_count = 1, .ip = "127.0.0.1", .port = std::to_string(port)}, {},
      chain{std::move(middleware)});
  app.add_route("GET", "/hello", [](const request&, response& res) {
    res.ok_200().set_body("hello");
  });
  if constexpr (chain::template asynchronous<request, response>) {
    app.add_route(
        "GET", "/item/:id",
        [](const request&, response& res, int id) -> common::task<> {
          co_await common::yield();
          res.ok_200().set_body(id);
        },
        middleware_chain{response_header_async{"route"}});
  } else {
    app.add_route(
        "GET", "/item/:id",
        [](const request&, response& res, int id) {
          res.ok_200().set_body(id);
        },
        middleware_chain{response_header{"route"}});
  }
  app.start();
  std::cout << "GET /hello or /item/42; press Enter to stop.\n";
  std::cin.get();
  app.stop();
}

// +===========================================================================+
// | [>] main                                                  ( entry-point ) |
// +---------------------------------------------------------------------------+
int main(int argc, char** argv) {
  unsigned port = 8080;
  if (argc > 3) return 1;
  if (argc > 1) {
    const std::string_view text(argv[1]);
    const auto [end, error] =
        std::from_chars(text.data(), text.data() + text.size(), port);
    if (error != std::errc{} || end != text.data() + text.size() || !port ||
        port > 65535)
      return 1;
  }
  if (argc == 3) {
    if (std::string_view(argv[2]) != "async") return 1;
    run(port, response_header_async{"global"});
  } else
    run(port, response_header{"global"});
}
