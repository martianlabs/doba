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
#include <chrono>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "engine_probe.h"
#include "test_helper.h"

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] operating_limits_tests                                 ( test-suite ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
namespace {
using namespace martianlabs::doba;
using probe = tests::unit::engine_probe;
using request = probe::request;
using response = probe::response;
using router = probe::router;
using policies = probe::policies;
using protocol::deserialization_status;
using protocol::http::v11::decoder;
using clock_type = probe::clock;
using common::sleep_for;
using common::task;
using common::yield;
using namespace std::chrono_literals;
}  // namespace

// +===========================================================================+
// | [>] decoder bounds huge incomplete heads and accepts exact  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "decoder bounds huge incomplete heads and accepts exact complete heads") {
  policies p;
  p.max_request_head_size = 64;
  for (std::size_t size : {63u, 64u, 65u, 1024u * 1024u}) {
    const std::string prefix = "GET / HTTP/1.1\r\nHost: a\r\nX: ";
    const std::string content(size - prefix.size() - 4, 'x');
    const std::string wire = prefix + content + "\r\n\r\n";
    for (const std::size_t cut : {std::size_t{0}, std::size_t{1}, size - 1}) {
      decoder<request, response> value(p);
      if (cut) {
        std::string_view first(wire.data(), cut);
        auto initial = value.deserialize(first);
        if (cut >= 64) {
          DOBA_EXPECT_EQUAL(initial.code,
                            deserialization_status::kInvalidSource);
          DOBA_EXPECT(initial.response.has_value());
          DOBA_EXPECT(initial.response->serialize().head.starts_with(
              "HTTP/1.1 431 Request Header Fields Too Large\r\n"));
          continue;
        }
        DOBA_EXPECT_EQUAL(initial.code,
                          deserialization_status::kMoreBytesNeeded);
        DOBA_EXPECT(!initial.request.has_value());
      }
      std::string_view input = std::string_view(wire).substr(cut);
      auto result = value.deserialize(input);
      DOBA_EXPECT_EQUAL(result.code,
                        size <= 64 ? deserialization_status::kSucceeded
                                   : deserialization_status::kInvalidSource);
      if (size <= 64) {
        DOBA_EXPECT(result.request.has_value());
        DOBA_EXPECT_EQUAL(result.request->get_absolute_path(), "/");
        DOBA_EXPECT_EQUAL(result.request->get_header("X").second, content);
        DOBA_EXPECT(input.empty());
      } else {
        DOBA_EXPECT(result.response.has_value());
        DOBA_EXPECT(result.response->serialize().head.starts_with(
            "HTTP/1.1 431 Request Header Fields Too Large\r\n"));
      }
    }
  }
  decoder<request, response> incomplete(p);
  const std::string wire =
      "GET / HTTP/1.1\r\nHost: a\r\nX: " + std::string(1000000, 'x');
  std::string_view input(wire.data(), 20);
  DOBA_EXPECT_EQUAL(incomplete.deserialize(input).code,
                    deserialization_status::kMoreBytesNeeded);
  input = std::string_view(wire).substr(20);
  auto result = incomplete.deserialize(input);
  DOBA_EXPECT_EQUAL(result.code, deserialization_status::kInvalidSource);
  DOBA_EXPECT(result.response.has_value());
  DOBA_EXPECT(result.response->serialize().head.starts_with(
      "HTTP/1.1 431 Request Header Fields Too Large\r\n"));
}

// +===========================================================================+
// | [>] pending HTTP bytes enforce exact boundaries before      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("pending HTTP bytes enforce exact boundaries before copying") {
  const std::string next_reply =
      "HTTP/1.1 200 OK\r\nDate: fixed\r\nContent-Length: 7\r\n\r\npayload";
  const std::string held_reply =
      "HTTP/1.1 200 OK\r\nDate: fixed\r\nContent-Length: 4\r\n\r\nwait";
  for (const auto limit :
       {next_reply.size() - 1, next_reply.size(), next_reply.size() + 1}) {
    router routes;
    auto owner = std::make_shared<const std::string>("wait");
    unsigned held_calls = 0, queued_calls = 0;
    routes.add("GET", "/wait", [&](const request&, response& res) {
      ++held_calls;
      res.ok_200()
          .set_header("Date", "fixed")
          .set_body(
              common::reader::shared(owner, std::as_bytes(std::span(*owner))),
              owner->size());
    });
    routes.add("GET", "/next", [&](const request&, response& res) {
      ++queued_calls;
      res.ok_200().set_header("Date", "fixed").set_body("payload");
    });
    policies limits;
    limits.max_pending_response_bytes = limit;
    probe current(routes, limits);
    current.hold_source = true;
    current.receive(probe::get("/wait") + probe::get("/next"));
    const bool rejected = limit < next_reply.size();
    DOBA_EXPECT_EQUAL(held_calls, 1u);
    DOBA_EXPECT_EQUAL(queued_calls, 1u);
    DOBA_EXPECT(current.held != nullptr);
    DOBA_EXPECT_EQUAL(current.outputs.size(), 1u);
    DOBA_EXPECT_EQUAL(current.closes, rejected ? 1 : 0);
    current.drain();
    DOBA_EXPECT(!current.held);
    DOBA_EXPECT_EQUAL(owner.use_count(), 1);
    DOBA_EXPECT_EQUAL(current.closes, rejected ? 1 : 0);
    DOBA_EXPECT_EQUAL(current.outputs.size(), rejected ? 1u : 2u);
    DOBA_EXPECT_EQUAL(current.wire,
                      rejected ? held_reply : held_reply + next_reply);
    if (rejected) {
      const auto bytes = current.wire;
      current.turn();
      current.receive(probe::get("/next"));
      DOBA_EXPECT_EQUAL(current.closes, 1);
      DOBA_EXPECT_EQUAL(queued_calls, 1u);
      DOBA_EXPECT_EQUAL(current.wire, bytes);
    } else {
      DOBA_EXPECT(!current.needs.turn_requested);
      DOBA_EXPECT(!current.needs.turn_at);
      DOBA_EXPECT(!current.needs.turn_after_output_drained);
    }
  }
}

// +===========================================================================+
// | [>] deferred raw input enforces exact boundaries while the  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "deferred raw input enforces exact boundaries while the window is full") {
  for (std::size_t bytes : {7U, 8U, 9U}) {
    router routes;
    int calls = 0;
    routes.add("GET", "/", [&](const request&, response&) -> task<> {
      ++calls;
      co_await sleep_for(1h);
    });
    policies limits;
    limits.max_pending_requests = 1;
    limits.max_deferred_input_size = 8;
    probe current(routes, limits);
    current.receive(probe::get("/"));
    const auto due = current.needs.turn_at;
    DOBA_EXPECT(due.has_value());
    DOBA_EXPECT(!current.needs.turn_requested);
    DOBA_EXPECT(!current.needs.turn_after_output_drained);
    current.receive(std::string(bytes, 'x'));
    DOBA_EXPECT_EQUAL(calls, 1);
    DOBA_EXPECT_EQUAL(current.closes, bytes > 8 ? 1 : 0);
    DOBA_EXPECT(current.outputs.empty());
    if (bytes <= 8) {
      DOBA_EXPECT_EQUAL(current.needs.turn_at, due);
      DOBA_EXPECT(!current.needs.turn_requested);
      current.turn(false);
      DOBA_EXPECT_EQUAL(current.needs.turn_at, due);
      DOBA_EXPECT_EQUAL(calls, 1);
      DOBA_EXPECT_EQUAL(current.closes, 0);
      DOBA_EXPECT(current.outputs.empty());
    } else {
      DOBA_EXPECT(!current.needs.turn_at);
      DOBA_EXPECT(!current.needs.turn_requested);
      DOBA_EXPECT(!current.needs.turn_after_output_drained);
      current.turn();
      current.receive(probe::get("/"));
      DOBA_EXPECT_EQUAL(calls, 1);
      DOBA_EXPECT_EQUAL(current.closes, 1);
      DOBA_EXPECT(current.outputs.empty());
    }
  }
}

// +===========================================================================+
// | [>] HTTP processing limits reject zero instead of enabling  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "HTTP processing limits reject zero instead of enabling unlimited work") {
  router routes;
  unsigned calls = 0;
  routes.add("GET", "/", [&](const request&, response& res) {
    ++calls;
    res.ok_200().set_header("Date", "fixed").set_body("ok");
  });
  for (int field = 0; field < 4; ++field) {
    for (const std::size_t configured : {0u, 1u}) {
      policies limits;
      if (field == 0) limits.max_pending_requests = configured;
      if (field == 1) limits.max_pending_response_bytes = configured;
      if (field == 2) limits.max_deferred_input_size = configured;
      if (field == 3) limits.max_task_steps_per_turn = configured;
      const auto before = calls;
      bool rejected = false;
      try {
        probe current(routes, limits);
        current.receive(probe::get("/"));
        DOBA_EXPECT_EQUAL(current.closes, 0);
        DOBA_EXPECT_EQUAL(current.outputs.size(), 1u);
        DOBA_EXPECT_EQUAL(
            current.wire,
            "HTTP/1.1 200 OK\r\nDate: fixed\r\nContent-Length: 2\r\n\r\nok");
      } catch (const std::invalid_argument&) {
        rejected = true;
      }
      DOBA_EXPECT_EQUAL(rejected, configured == 0);
      DOBA_EXPECT_EQUAL(calls - before, configured == 0 ? 0u : 1u);
    }
  }
}
