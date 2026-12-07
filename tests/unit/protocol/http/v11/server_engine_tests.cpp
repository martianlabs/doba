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

#include <functional>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "../../../../helpers/tool_response.h"
#include "http_server.h"
#include "protocol/http/common/auth/basic.h"
#include "protocol/http/common/auth/bearer.h"
#include "protocol/processing_result.h"
#include "test_helper.h"

#ifdef DOBA_ENABLE_TLS
#include "https_server.h"
#endif

namespace {
using martianlabs::doba::protocol::processing_result;
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] usings                                                     ( public ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
using martianlabs::doba::http_server;
#ifdef DOBA_ENABLE_TLS
using martianlabs::doba::https_server;
#endif
using martianlabs::doba::common::reader;
using martianlabs::doba::protocol::http::router;
namespace protocol = martianlabs::doba::protocol;
namespace http = martianlabs::doba::protocol::http::v11;
namespace tr = martianlabs::doba::transport;

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] observation                                                ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct observation {
  // +=========================================================================+
  // | [>] ATTRIBUTEs                                               ( public ) |
  // +-------------------------------------------------------------------------+
  int starts{0};
  int stops{0};
  bool fail_start{false};
  std::string bytes;
  std::string request;
  int configuration{0};
  int engines{0}, received{0};
  std::size_t body_limit{0};
} observed;

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] fake_transport                                             ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
template <typename ENty, typename FNty>
struct fake_transport {
  // +=========================================================================+
  // | [>] USINGs                                                   ( public ) |
  // +-------------------------------------------------------------------------+
  using policies_type = std::unique_ptr<int>;
  // +=========================================================================+
  // | [>] CONSTRUCTORs/DESTRUCTORs                                 ( public ) |
  // +-------------------------------------------------------------------------+
  fake_transport(policies_type configuration, FNty create_engine)
      : factory(std::move(create_engine)) {
    observed.configuration = configuration ? *configuration : 0;
  }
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
    if (observed.fail_start) throw std::runtime_error("start failed");
    observed.starts++;
    const std::string request = observed.request.empty()
                                    ? "GET / HTTP/1.1\r\nHost: localhost\r\n"
                                      "\r\n"
                                    : observed.request;
    for (int i = 0; i < 2; i++) {
      auto value = factory();
      value.set_on_send([](std::string_view head, std::string_view body,
                           std::unique_ptr<reader> source) {
        observed.bytes.append(head);
        observed.bytes.append(body);
        if (source) source->read_all(observed.bytes);
      });
      value.set_on_close([]() {});
      value.on_bytes_received(request);
    }
  }
  // +=========================================================================+
  // | [>] stop                                                     ( public ) |
  // +-------------------------------------------------------------------------+
  void stop() { observed.stops++; }
  // +=========================================================================+
  // | [>] ATTRIBUTEs                                               ( public ) |
  // +-------------------------------------------------------------------------+
  FNty factory;
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] bad_transport                                              ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
template <typename ENty, typename FNty>
struct bad_transport : fake_transport<ENty, FNty> {
  using fake_transport<ENty, FNty>::fake_transport;
  // +=========================================================================+
  // | [>] stop                                                     ( public ) |
  // +-------------------------------------------------------------------------+
  int stop();
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] bad_start_transport                                        ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
template <typename ENty, typename FNty>
struct bad_start_transport : fake_transport<ENty, FNty> {
  using fake_transport<ENty, FNty>::fake_transport;
  // +=========================================================================+
  // | [>] start                                                    ( public ) |
  // +-------------------------------------------------------------------------+
  void start(const char*, const char*);
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] bad_policies_transport                                     ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
template <typename ENty, typename FNty>
struct bad_policies_transport : fake_transport<ENty, FNty> {
  using fake_transport<ENty, FNty>::fake_transport;
  using policies_type = tr::tcp_policies;
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] private_policies_transport                                 ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
template <typename ENty, typename FNty>
struct private_policies_transport : fake_transport<ENty, FNty> {
  using fake_transport<ENty, FNty>::fake_transport;

 private:
  using policies_type = typename fake_transport<ENty, FNty>::policies_type;
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] bad_engine                                                 ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct bad_engine : http::engine<http::request, http::response> {
  // +=========================================================================+
  // | [>] CONSTRUCTORs                                             ( public ) |
  // +-------------------------------------------------------------------------+
  explicit bad_engine(http::policies);
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] bad_receive_engine                                         ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct bad_receive_engine : http::engine<http::request, http::response> {
  // +=========================================================================+
  // | [>] on_bytes_received                                        ( public ) |
  // +-------------------------------------------------------------------------+
  void on_bytes_received(const char*, std::size_t);
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] bad_send_engine                                            ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct bad_send_engine : http::engine<http::request, http::response> {
  // +=========================================================================+
  // | [>] set_on_send                                              ( public ) |
  // +-------------------------------------------------------------------------+
  void set_on_send(std::function<void(const char*, std::size_t)>);
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] custom_request                                             ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct custom_request {};
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] custom_response                                            ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct custom_response {};
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] custom_routes                                              ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct custom_routes final {};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] custom_engine                                              ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct custom_engine {
  using policies_type = http::policies;

  template <typename ROty>
  custom_engine(const policies_type& limits, const ROty&) {
    ++observed.engines;
    observed.body_limit = limits.max_request_body_size;
  }
  // +=========================================================================+
  // | [>] set_on_send                                              ( public ) |
  // +-------------------------------------------------------------------------+
  void set_on_send(protocol::send_delegate) {}
  // +=========================================================================+
  // | [>] set_on_close                                             ( public ) |
  // +-------------------------------------------------------------------------+
  void set_on_close(std::function<void()>) {}
  // +=========================================================================+
  // | [>] on_bytes_received                                        ( public ) |
  // +-------------------------------------------------------------------------+
  processing_result on_bytes_received(std::string_view bytes) {
    if (bytes != "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n")
      throw std::runtime_error("Custom engine received different input");
    ++observed.received;
    return {};
  }
  // +=========================================================================+
  // | [>] on_processing_turn                                       ( public ) |
  // +-------------------------------------------------------------------------+
  processing_result on_processing_turn(bool) { return {}; }
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] asserts                                                    ( static ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
static_assert(!protocol::contracts::engine<bad_receive_engine>);
static_assert(!protocol::contracts::engine<bad_send_engine>);
static_assert(!protocol::contracts::engine_factory<
              decltype([]() { return 0; }),
              http::engine<http::request, http::response>>);
static_assert(!protocol::contracts::engine_factory<
              decltype([](int) -> http::engine<http::request, http::response> {
                throw 0;
              }),
              http::engine<http::request, http::response>>);
static_assert(!protocol::contracts::engine_factory<
              decltype([value = 0]() mutable
                           -> http::engine<http::request, http::response> {
                value++;
                throw value;
              }),
              http::engine<http::request, http::response>>);

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] accepts_server                                            ( concept ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
template <typename ENty, template <typename, typename> class TRty>
concept accepts_server = requires {
  typename http_server<http::request, http::response,
                       router<http::request, http::response>, ENty, TRty>;
};

template <typename RQty, typename RSty, typename ROty>
concept accepts_custom_http_server = requires {
  typename http_server<RQty, RSty, ROty, custom_engine, fake_transport>;
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] asserts                                                    ( static ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
static_assert(
    protocol::contracts::engine<http::engine<http::request, http::response>>);
static_assert(!std::constructible_from<
              http::engine<http::request, http::response>, http::policies>);
static_assert(accepts_server<http::engine<http::request, http::response>,
                             fake_transport>);
static_assert(
    accepts_server<http::engine<http::request, http::response>, tr::tcp>);
static_assert(!accepts_server<http::engine<http::request, http::response>,
                              bad_transport>);
static_assert(!accepts_server<http::engine<http::request, http::response>,
                              bad_start_transport>);
static_assert(!accepts_server<http::engine<http::request, http::response>,
                              bad_policies_transport>);
static_assert(!accepts_server<http::engine<http::request, http::response>,
                              private_policies_transport>);
static_assert(protocol::contracts::engine<bad_engine>);
static_assert(!accepts_server<bad_engine, fake_transport>);
static_assert(!accepts_server<int, fake_transport>);
static_assert(
    accepts_custom_http_server<http::request, http::response,
                               router<http::request, http::response>>);
static_assert(
    !accepts_custom_http_server<custom_request, http::response,
                                router<http::request, http::response>>);
static_assert(
    !accepts_custom_http_server<http::request, custom_response,
                                router<http::request, http::response>>);
static_assert(
    !accepts_custom_http_server<http::request, http::response, custom_routes>);

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] usings                                                     ( public ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
namespace auth = martianlabs::doba::protocol::http::auth;
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] custom_auth                                                ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct custom_auth {
  int& checks;
  // +=========================================================================+
  // | [>] authenticate                                             ( public ) |
  // +-------------------------------------------------------------------------+
  auth::authentication_result authenticate(const http::request&) const {
    checks++;
    return {auth::authentication_status::kAccepted, {}};
  }
};
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] invalid_auth                                               ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct invalid_auth {
  // +=========================================================================+
  // | [>] authenticate                                             ( public ) |
  // +-------------------------------------------------------------------------+
  bool authenticate(const http::request&) const { return true; }
};
static_assert(!auth::contracts::provider<invalid_auth, http::request>);
template <typename Aty>
concept registered_auth = requires(
    http_server<http::request, http::response,
                router<http::request, http::response>,
                http::engine<http::request, http::response>, fake_transport,
                auth::basic, auth::bearer, custom_auth>& server) {
  server.template add_route<Aty>("GET", "/",
                                 [](const http::request&, http::response&) {});
};
static_assert(registered_auth<custom_auth>);
static_assert(!registered_auth<invalid_auth>);
#ifdef DOBA_ENABLE_TLS
static_assert(
    std::constructible_from<
        https_server<http::request, http::response,
                     router<http::request, http::response>,
                     http::engine<http::request, http::response>, auth::bearer>,
        tr::tls_policies, http::policies, std::tuple<auth::bearer>>);
#endif

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] asserts                                                    ( static ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
static_assert(
    std::same_as<typename tr::tcp<
                     http::engine<http::request, http::response>,
                     http::detail::engine_factory<
                         http::engine<http::request, http::response>,
                         router<http::request, http::response>>>::policies_type,
                 tr::tcp_policies>);
static_assert(std::constructible_from<
              http_server<http::request, http::response,
                          router<http::request, http::response>,
                          http::engine<http::request, http::response>,
                          fake_transport>,
              std::unique_ptr<int>>);
static_assert(std::constructible_from<
              http_server<http::request, http::response,
                          router<http::request, http::response>,
                          http::engine<http::request, http::response>,
                          fake_transport>,
              std::unique_ptr<int>, http::policies>);
static_assert(!std::constructible_from<
              http_server<http::request, http::response,
                          router<http::request, http::response>,
                          http::engine<http::request, http::response>,
                          fake_transport>,
              http::policies, std::unique_ptr<int>>);
static_assert(!std::constructible_from<
              http_server<http::request, http::response,
                          router<http::request, http::response>,
                          http::engine<http::request, http::response>,
                          fake_transport>,
              tr::tcp_policies, http::policies>);

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] controller                                                 ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct controller {
  // +=========================================================================+
  // | [>] CONSTRUCTORs/DESTRUCTORs                                 ( public ) |
  // +-------------------------------------------------------------------------+
  explicit controller(int& calls) : calls_(calls) {}
  // +=========================================================================+
  // | [>] register_routes                                          ( public ) |
  // +-------------------------------------------------------------------------+
  template <typename ROty>
  void register_routes(ROty& routes) {
    routes.add("GET", "/", &controller::handle);
  }
  // +=========================================================================+
  // | [>] handle                                                   ( public ) |
  // +-------------------------------------------------------------------------+
  void handle(const http::request&, http::response& res) {
    res.ok_200();
    res.set_body(std::to_string(++calls_));
    return;
  }
  // +=========================================================================+
  // | [>] ATTRIUBUTEs                                              ( public ) |
  // +-------------------------------------------------------------------------+
  int& calls_;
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

}  // namespace

// +===========================================================================+
// | [>] HTTP server accepts a custom engine                     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("HTTP server accepts a custom engine") {
  observed = {};
  http_server<http::request, http::response,
              router<http::request, http::response>, custom_engine,
              fake_transport>
      value(std::make_unique<int>(5), {.max_request_body_size = 2});
  value.start();
  DOBA_EXPECT_EQUAL(observed.starts, 1);
  DOBA_EXPECT_EQUAL(observed.configuration, 5);
  DOBA_EXPECT_EQUAL(observed.engines, 2);
  DOBA_EXPECT_EQUAL(observed.received, 2);
  DOBA_EXPECT_EQUAL(observed.body_limit, 2U);
  value.stop();
  DOBA_EXPECT_EQUAL(observed.stops, 1);
}

// +===========================================================================+
// | [>] server shares its router between engines                ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("server shares its router between engines") {
  observed = {};
  int calls = 0;
  auto transport_configuration = std::make_unique<int>(3);
  {
    http_server<http::request, http::response,
                router<http::request, http::response>,
                http::engine<http::request, http::response>, fake_transport>
        value(std::move(transport_configuration));
    value.add_controller<controller>(calls);
    value.start();
    value.start();
    DOBA_EXPECT_EQUAL(observed.starts, 1);
    DOBA_EXPECT_EQUAL(calls, 2);
    DOBA_EXPECT_EQUAL(observed.configuration, 3);
    DOBA_EXPECT(observed.bytes.find("\r\n\r\n1HTTP/1.1") != std::string::npos);
    expect_responses(observed.bytes, {{200, "1"}, {200, "2"}});
    bool rejected = false;
    try {
      value.add_route(
          "GET", "/late",
          [](const http::request&, http::response& res) { res.ok_200(); });
    } catch (const std::runtime_error&) {
      rejected = true;
    }
    DOBA_EXPECT(rejected);
    rejected = false;
    try {
      value.add_controller<controller>(calls);
    } catch (const std::runtime_error&) {
      rejected = true;
    }
    DOBA_EXPECT(rejected);
    value.stop();
    value.stop();
    DOBA_EXPECT_EQUAL(observed.stops, 1);
    value.add_route(
        "GET", "/new",
        [](const http::request&, http::response& res) { res.ok_200(); });
    value.start();
    DOBA_EXPECT_EQUAL(calls, 4);
  }
  DOBA_EXPECT_EQUAL(observed.stops, 2);

  expect_responses(observed.bytes,
                   {{200, "1"}, {200, "2"}, {200, "3"}, {200, "4"}});
}

// +===========================================================================+
// | [>] server recovers from startup failure                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("server recovers from startup failure") {
  observed = {};
  observed.fail_start = true;
  http_server<http::request, http::response,
              router<http::request, http::response>,
              http::engine<http::request, http::response>, fake_transport>
      value({}, {.max_request_body_size = 1});
  bool failed = false;
  try {
    value.start();
  } catch (const std::runtime_error&) {
    failed = true;
  }
  DOBA_EXPECT(failed);
  value.add_route("GET", "/", [](const http::request&, http::response& res) {
    res.ok_200();
    res.set_body("ready");
    return;
  });
  observed.fail_start = false;
  value.start();
  DOBA_EXPECT(observed.bytes.ends_with("\r\n\r\nready"));
  value.stop();
  DOBA_EXPECT_EQUAL(observed.stops, 1);

  DOBA_EXPECT_EQUAL(observed.starts, 1);
  expect_responses(observed.bytes, {{200, "ready"}, {200, "ready"}});
}

// +===========================================================================+
// | [>] engine factories preserve policies and independence     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("engine factories preserve policies and independence") {
  router<http::request, http::response> routes;
  int calls = 0;
  routes.add("GET", "/first", [&](const http::request&, http::response& res) {
    calls++;
    res.ok_200();
    res.set_body("first");
    return;
  });
  http::policies configuration;
  configuration.max_request_body_size = 1;
  auto factory = http::detail::make_engine_factory<
      http::engine<http::request, http::response>>(configuration, routes);
  configuration.max_request_body_size = 100;
  auto first = factory();
  auto second = factory();
  http::engine<http::request, http::response>* engines[] = {&first, &second};
  std::string bytes[2];
  int closed[2] = {};
  for (int i = 0; i < 2; i++) {
    engines[i]->set_on_send([&, i](std::string_view head, std::string_view body,
                                   std::unique_ptr<reader> source) {
      bytes[i].append(head);
      bytes[i].append(body);
      if (source) source->read_all(bytes[i]);
    });
    engines[i]->set_on_close([&, i]() { closed[i]++; });
  }
  const std::string partial = "GET /first HTTP/1.1\r\nHost: local";
  first.on_bytes_received(partial);
  const std::string complete = partial + "host\r\n\r\n";
  second.on_bytes_received(complete);
  DOBA_EXPECT(bytes[0].empty());
  expect_responses(bytes[1], {{200, "first"}});
  DOBA_EXPECT_EQUAL(calls, 1);
  first.on_bytes_received(std::string_view(complete).substr(partial.size()));
  DOBA_EXPECT_EQUAL(calls, 2);
  expect_responses(bytes[0], {{200, "first"}});
  const std::string rejected =
      "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: 2\r\n\r\n";
  for (int i = 0; i < 2; i++) {
    bytes[i].clear();
    engines[i]->on_bytes_received(rejected);
    expect_responses(bytes[i], {{413, "Invalid request content!"}});
    DOBA_EXPECT_EQUAL(closed[i], 1);
  }
  DOBA_EXPECT_EQUAL(calls, 2);
}

// +===========================================================================+
// | [>] server forwards engine policies to every connection     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("server forwards engine policies to every connection") {
  observed = {};
  observed.request =
      "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: 2\r\n\r\n";
  int calls = 0;
  http_server<http::request, http::response,
              router<http::request, http::response>,
              http::engine<http::request, http::response>, fake_transport>
      value(std::make_unique<int>(7), {.max_request_body_size = 1});
  value.add_route("POST", "/", [&](const http::request&, http::response& res) {
    calls++;
    res.ok_200();
  });
  value.start();
  DOBA_EXPECT_EQUAL(observed.configuration, 7);
  DOBA_EXPECT_EQUAL(calls, 0);
  const auto first = observed.bytes.find("HTTP/1.1 413 ");
  DOBA_EXPECT_EQUAL(first, 0);
  const auto second = observed.bytes.find("HTTP/1.1 413 ", 1);
  DOBA_EXPECT(second != std::string::npos);
  value.stop();
  DOBA_EXPECT_EQUAL(observed.stops, 1);

  expect_responses(observed.bytes, {{413, "Invalid request content!"},
                                    {413, "Invalid request content!"}});
  observed.bytes.clear();
  observed.request =
      "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: 1\r\n\r\nx";
  value.start();
  DOBA_EXPECT_EQUAL(calls, 2);
  expect_responses(observed.bytes, {{200, ""}, {200, ""}});
  value.stop();
  DOBA_EXPECT_EQUAL(observed.stops, 2);
}

// +===========================================================================+
// | [>] server owns and selects authentication providers        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("server owns and selects authentication providers across engines") {
  observed = {};
  int checks = 0;
  http_server<http::request, http::response,
              router<http::request, http::response>,
              http::engine<http::request, http::response>, fake_transport,
              auth::basic, auth::bearer, custom_auth>
      value({}, {},
            std::tuple{auth::basic{"demo", [](auto, auto) { return false; }},
                       auth::bearer{"demo", [](auto) { return false; }},
                       custom_auth{checks}});
  value.add_route<custom_auth>(
      "GET", "/",
      [](const http::request&, http::response& res) { res.ok_200(); });
  value.start();
  DOBA_EXPECT_EQUAL(checks, 2);
  bool rejected = false;
  try {
    value.add_route<custom_auth>("GET", "/late",
                                 [](const http::request&, http::response&) {});
  } catch (const std::runtime_error&) {
    rejected = true;
  }
  DOBA_EXPECT(rejected);
  value.stop();
  value.start();
  DOBA_EXPECT_EQUAL(checks, 4);
  value.stop();

  expect_responses(observed.bytes,
                   {{200, ""}, {200, ""}, {200, ""}, {200, ""}});
  DOBA_EXPECT_EQUAL(observed.starts, 2);
  DOBA_EXPECT_EQUAL(observed.stops, 2);
}
