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
#include <stdexcept>
#include <string>

#include "../../../../helpers/concurrency.h"
#include "protocol/http/v11/decoder.h"
#include "protocol/http/v11/engine.h"
#include "protocol/http/v11/request.h"
#include "protocol/http/v11/response.h"
#include "test_helper.h"

namespace {
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] general                                                    ( usings ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
using namespace martianlabs::doba;
using namespace martianlabs::doba::protocol::http::v11;
using protocol::http::router;
constexpr std::string_view next = "GET /next HTTP/1.1\r\nHost: x\r\n\r\n";
}  // namespace

// +===========================================================================+
// | [>] body one byte above the limit                           ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("detection rejects a body one byte above its configured limit") {
  policies configuration;
  configuration.max_request_body_size = 4;
  decoder<request, response> parser(configuration);
  const std::string wire =
      "POST / HTTP/1.1\r\nHost: x\r\nContent-Length: 5\r\n\r\n12345";
  std::string_view input(wire);
  const auto result = parser.deserialize(input);
  DOBA_EXPECT(result.code == protocol::deserialization_status::kInvalidSource);
  DOBA_EXPECT(!result.request.has_value());
  decoder<request, response> exact(configuration);
  const std::string allowed =
      "POST / HTTP/1.1\r\nHost: x\r\nContent-Length: 4\r\n\r\n1234";
  input = allowed;
  const auto accepted = exact.deserialize(input);
  DOBA_EXPECT_EQUAL(accepted.code,
                    protocol::deserialization_status::kSucceeded);
  DOBA_EXPECT(accepted.request.has_value());
  DOBA_EXPECT(input.empty());
  DOBA_EXPECT(accepted.request->has_body_reader());
  DOBA_EXPECT(accepted.request->get_body_reader() != nullptr);
  std::array<std::byte, 4> bytes{};
  const auto state = accepted.request->get_body_reader()->read(bytes);
  DOBA_EXPECT(!state.has_error && state.complete);
  DOBA_EXPECT_EQUAL(state.produced, bytes.size());
  DOBA_EXPECT_EQUAL(
      std::string_view(reinterpret_cast<const char*>(bytes.data()),
                       bytes.size()),
      "1234");
}

// +===========================================================================+
// | [>] hold the next response until the first finishes         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("detection queues a successor response until the first completes") {
  router<request, response> routes;
  routes.add("GET", "/first",
             [&](const request&, response& res) -> common::task<void> {
               co_await common::yield();
               res.ok_200().set_header("Date", "fixed").set_body("first");
             });
  routes.add("GET", "/next", [](const request&, response& res) {
    res.ok_200().set_header("Date", "fixed").set_body("second");
  });
  engine<request, response> current({}, routes);
  int sends = 0;
  std::string wire;
  current.set_on_send([&](std::string_view head, std::string_view body,
                          std::unique_ptr<common::reader> source) {
    ++sends;
    wire.append(head).append(body);
    if (source) {
      source->read_all(wire);
      if (!source->eof() || source->failed())
        throw std::runtime_error("Incomplete queued response source");
    }
  });
  current.set_on_close([] {});
  current.on_bytes_received("GET /first HTTP/1.1\r\nHost: x\r\n\r\n" +
                            std::string(next));
  // Keep the next response while the first task is suspended.
  DOBA_EXPECT_EQUAL(sends, 0);
  current.on_processing_turn(true);
  DOBA_EXPECT_EQUAL(sends, 2);
  DOBA_EXPECT_EQUAL(wire,
                    "HTTP/1.1 200 OK\r\nDate: fixed\r\nContent-Length: 5\r\n"
                    "\r\nfirstHTTP/1.1 200 OK\r\nDate: fixed\r\n"
                    "Content-Length: 6\r\n\r\nsecond");
}

// +===========================================================================+
// | [>] no dispatch after terminal rejection                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("detection never dispatches a successor after terminal rejection") {
  router<request, response> routes;
  int dispatched = 0, closes = 0;
  routes.add("GET", "/next", [&](const request&, response& res) {
    ++dispatched;
    res.ok_200().set_header("Date", "fixed").set_body("forbidden");
  });
  int sends = 0;
  std::string wire;
  auto capture = [&](std::string_view head, std::string_view body,
                     std::unique_ptr<common::reader> source) {
    ++sends;
    wire.append(head).append(body);
    if (source) {
      source->read_all(wire);
      if (!source->eof() || source->failed())
        throw std::runtime_error("Incomplete rejection response source");
    }
  };
  // The same route must be reachable on a fresh valid connection.
  engine<request, response> valid({}, routes);
  valid.set_on_send(capture);
  int valid_closes = 0;
  valid.set_on_close([&] { ++valid_closes; });
  valid.on_bytes_received(next);
  DOBA_EXPECT_EQUAL(dispatched, 1);
  DOBA_EXPECT_EQUAL(sends, 1);
  DOBA_EXPECT_EQUAL(valid_closes, 0);
  DOBA_EXPECT_EQUAL(wire,
                    "HTTP/1.1 200 OK\r\nDate: fixed\r\nContent-Length: 9\r\n"
                    "\r\nforbidden");
  dispatched = sends = 0;
  wire.clear();
  engine<request, response> current({}, routes);
  current.set_on_send(capture);
  current.set_on_close([&] { ++closes; });
  current.on_bytes_received("GET /invalid HTTP/1.1\r\n\r\n" +
                            std::string(next));
  DOBA_EXPECT_EQUAL(dispatched, 0);
  DOBA_EXPECT_EQUAL(closes, 1);
  DOBA_EXPECT_EQUAL(sends, 1);
  DOBA_EXPECT(wire.starts_with("HTTP/1.1 400 "));
  DOBA_EXPECT(wire.find("forbidden") == std::string::npos);
  const std::string rejected = wire;
  current.on_bytes_received(next);
  current.on_processing_turn(true);
  DOBA_EXPECT_EQUAL(dispatched, 0);
  DOBA_EXPECT_EQUAL(closes, 1);
  DOBA_EXPECT_EQUAL(sends, 1);
  DOBA_EXPECT_EQUAL(wire, rejected);
}
