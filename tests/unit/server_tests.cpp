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

#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "protocol/processing_result.h"
#include "server.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::common::reader;
using martianlabs::doba::protocol::processing_result;
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] line_engine                                                ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct line_engine {
  // +=========================================================================+
  // | [>] policies_type                                            ( struct ) |
  // +-------------------------------------------------------------------------+
  struct policies_type {};

  // +=========================================================================+
  // | [>] set_on_send                                              ( public ) |
  // +-------------------------------------------------------------------------+
  void set_on_send(martianlabs::doba::protocol::send_delegate output) {
    on_send = std::move(output);
  }
  // +=========================================================================+
  // | [>] set_on_close                                             ( public ) |
  // +-------------------------------------------------------------------------+
  void set_on_close(std::function<void()>) {}
  // +=========================================================================+
  // | [>] on_bytes_received                                        ( public ) |
  // +-------------------------------------------------------------------------+
  processing_result on_bytes_received(std::string_view input) {
    on_send("echo: ", input, nullptr);
    return {};
  }
  // +=========================================================================+
  // | [>] on_processing_turn                                       ( public ) |
  // +-------------------------------------------------------------------------+
  processing_result on_processing_turn(bool) { return {}; }

  martianlabs::doba::protocol::send_delegate on_send;
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] observation                                                ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct observation {
  int constructions{0};
  int starts{0};
  int quiesces{0};
  int stops{0};
  int engines{0};
  bool fail_start{false};
  bool fail_construct{false};
  bool fail_started_callback{false};
  std::string events;
  std::string output;
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] memory_transport                                           ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
template <typename ENty, typename FNty>
struct memory_transport {
  using policies_type = observation*;

  memory_transport(policies_type state, FNty factory)
      : state(state), factory(std::move(factory)) {
    state->constructions++;
    state->events += 'c';
    if (state->fail_construct) throw std::runtime_error("construction failed");
  }
  // +=========================================================================+
  // | [>] set_on_connection                                        ( public ) |
  // +-------------------------------------------------------------------------+
  void set_on_connection(std::function<void()> callback) {
    on_connection = std::move(callback);
  }
  // +=========================================================================+
  // | [>] set_on_disconnection                                     ( public ) |
  // +-------------------------------------------------------------------------+
  void set_on_disconnection(std::function<void()> callback) {
    on_disconnection = std::move(callback);
  }
  // +=========================================================================+
  // | [>] start                                                    ( public ) |
  // +-------------------------------------------------------------------------+
  void start() {
    state->events += 't';
    if (state->fail_start) throw std::runtime_error("start failed");
    state->starts++;
    on_connection();
    auto engine = factory();
    engine.set_on_send([this](std::string_view head, std::string_view body,
                              std::unique_ptr<reader>) {
      state->output.append(head);
      state->output.append(body);
    });
    engine.set_on_close([]() {});
    constexpr char input[] = "line\n";
    engine.on_bytes_received(std::string_view(input, sizeof(input) - 1));
  }
  // +=========================================================================+
  // | [>] quiesce                                                  ( public ) |
  // +-------------------------------------------------------------------------+
  void quiesce() {
    state->events += 'q';
    state->quiesces++;
  }
  // +=========================================================================+
  // | [>] stop                                                     ( public ) |
  // +-------------------------------------------------------------------------+
  void stop() {
    state->events += 'x';
    state->stops++;
    on_disconnection();
  }

  policies_type state;
  FNty factory;
  std::function<void()> on_connection;
  std::function<void()> on_disconnection;
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] observed_server                                             ( class ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
class observed_server
    : public martianlabs::doba::server<
          line_engine,
          memory_transport<line_engine, std::function<line_engine()>>> {
 public:
  // +=========================================================================+
  // | [>] CONSTRUCTORs                                             ( public ) |
  // +-------------------------------------------------------------------------+
  explicit observed_server(observation* state)
      : server(state,
               std::function<line_engine()>([]() { return line_engine{}; })) {
    this->set_on_starting([state]() { state->events += 'a'; });
    this->set_on_started([state]() {
      state->events += 's';
      if (state->fail_started_callback) {
        throw std::runtime_error("started callback failed");
      }
    });
    this->set_on_start_failed([state]() { state->events += 'f'; });
    this->set_on_stopping([state]() { state->events += 'd'; });
    this->set_on_stopped([state]() { state->events += 'p'; });
  }
};
}  // namespace

// +===========================================================================+
// | [>] server composes a non-HTTP engine                       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("server composes a non-HTTP engine") {
  observation observed;
  auto create_engine = [&observed]() {
    observed.engines++;
    return line_engine{};
  };
  static_assert(!std::is_copy_constructible_v<martianlabs::doba::server<
                    line_engine,
                    memory_transport<line_engine, decltype(create_engine)>>>);
  static_assert(!std::is_move_constructible_v<martianlabs::doba::server<
                    line_engine,
                    memory_transport<line_engine, decltype(create_engine)>>>);
  {
    martianlabs::doba::server<
        line_engine, memory_transport<line_engine, decltype(create_engine)>>
        value(&observed, create_engine);
    DOBA_EXPECT_EQUAL(observed.constructions, 0);
    value.start();
    value.start();
    DOBA_EXPECT_EQUAL(observed.starts, 1);
    DOBA_EXPECT_EQUAL(observed.constructions, 1);
    DOBA_EXPECT_EQUAL(observed.engines, 1);
    DOBA_EXPECT_EQUAL(observed.output, "echo: line\n");
    value.stop();
    value.stop();
    DOBA_EXPECT_EQUAL(observed.quiesces, 1);
    DOBA_EXPECT_EQUAL(observed.stops, 1);
    value.start();
    DOBA_EXPECT_EQUAL(observed.starts, 2);
    DOBA_EXPECT_EQUAL(observed.constructions, 1);
  }
  DOBA_EXPECT_EQUAL(observed.quiesces, 2);
  DOBA_EXPECT_EQUAL(observed.stops, 2);
}

// +===========================================================================+
// | [>] server retries after transport startup failure          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("server retries after transport startup failure") {
  observation observed;
  observed.fail_start = true;
  auto create_engine = []() { return line_engine{}; };
  martianlabs::doba::server<
      line_engine, memory_transport<line_engine, decltype(create_engine)>>
      value(&observed, create_engine);
  bool failed = false;
  try {
    value.start();
  } catch (const std::runtime_error&) {
    failed = true;
  }
  DOBA_EXPECT(failed);
  DOBA_EXPECT_EQUAL(observed.stops, 0);
  observed.fail_start = false;
  value.start();
  DOBA_EXPECT_EQUAL(observed.starts, 1);
  value.stop();
  DOBA_EXPECT_EQUAL(observed.stops, 1);
}

// +===========================================================================+
// | [>] server emits lifecycle events in order                  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("server emits lifecycle events in order") {
  observation observed;
  observed.fail_start = true;
  observed_server value(&observed);
  bool failed = false;
  try {
    value.start();
  } catch (const std::runtime_error&) {
    failed = true;
  }
  DOBA_EXPECT(failed);
  DOBA_EXPECT_EQUAL(observed.events, "actf");
  observed.fail_start = false;
  value.start();
  value.start();
  value.stop();
  value.stop();
  DOBA_EXPECT_EQUAL(observed.events, "actfatsqdxp");
}

// +===========================================================================+
// | [>] server stays running after started callback throws      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("server stays running after started callback throws") {
  observation observed;
  observed.fail_started_callback = true;
  observed_server value(&observed);
  bool failed = false;
  try {
    value.start();
  } catch (const std::runtime_error&) {
    failed = true;
  }
  DOBA_EXPECT(failed);
  DOBA_EXPECT_EQUAL(observed.events, "acts");
  DOBA_EXPECT_EQUAL(observed.starts, 1);
  observed.fail_started_callback = false;
  value.start();
  DOBA_EXPECT_EQUAL(observed.events, "acts");
  DOBA_EXPECT_EQUAL(observed.starts, 1);
  value.stop();
  DOBA_EXPECT_EQUAL(observed.events, "actsqdxp");
}

// +===========================================================================+
// | [>] server reports deferred transport construction failure  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("server reports deferred transport construction failure") {
  observation observed;
  observed.fail_construct = true;
  observed_server value(&observed);
  bool failed = false;
  try {
    value.start();
  } catch (const std::runtime_error&) {
    failed = true;
  }
  DOBA_EXPECT(failed);
  DOBA_EXPECT_EQUAL(observed.constructions, 1);
  DOBA_EXPECT_EQUAL(observed.starts, 0);
  DOBA_EXPECT_EQUAL(observed.events, "acf");
  observed.fail_construct = false;
  failed = false;
  try {
    value.start();
  } catch (const std::runtime_error&) {
    failed = true;
  }
  DOBA_EXPECT(failed);
  DOBA_EXPECT_EQUAL(observed.constructions, 1);
}

// +===========================================================================+
// | [>] server retains move-only engine factory                 ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("server retains move-only engine factory") {
  // +=========================================================================+
  // | [>] owner_state                                              ( struct ) |
  // +-------------------------------------------------------------------------+
  struct owner_state {
    int& released;
    // +=======================================================================+
    // | [>] owner_state                                            ( public ) |
    // +-----------------------------------------------------------------------+
    ~owner_state() { ++released; }
  };
  observation observed;
  int invoked = 0, released = 0;
  {
    auto create_engine = [owner = std::make_unique<owner_state>(released),
                          &invoked]() {
      if (!owner) throw std::runtime_error("Factory lost its owner");
      ++invoked;
      return line_engine{};
    };
    martianlabs::doba::server<
        line_engine, memory_transport<line_engine, decltype(create_engine)>>
        value(&observed, std::move(create_engine));
    DOBA_EXPECT_EQUAL(observed.constructions, 0);
    value.start();
    DOBA_EXPECT_EQUAL(observed.constructions, 1);
    DOBA_EXPECT_EQUAL(invoked, 1);
    DOBA_EXPECT_EQUAL(released, 0);
    DOBA_EXPECT_EQUAL(observed.output, "echo: line\n");
    value.stop();
    value.start();
    DOBA_EXPECT_EQUAL(invoked, 2);
    DOBA_EXPECT_EQUAL(released, 0);
    DOBA_EXPECT_EQUAL(observed.output, "echo: line\necho: line\n");
    value.stop();
  }
  DOBA_EXPECT_EQUAL(released, 1);
}
