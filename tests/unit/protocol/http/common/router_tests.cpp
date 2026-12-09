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

#include <concepts>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "common/task_execution.h"
#include "protocol/http/common/router.h"
#include "protocol/http/common/router_match_result.h"
#include "protocol/http/v11/contracts.h"
#include "router_value_response.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::tests::unit::router_value_response;
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] request                                                    ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct request {
  // +=========================================================================+
  // | [>] ATTRIBUTEs                                               ( public ) |
  // +-------------------------------------------------------------------------+
  int event{0};
};

using martianlabs::doba::common::task;
using martianlabs::doba::common::task_execution;
using martianlabs::doba::protocol::http::router;
using martianlabs::doba::protocol::http::router_match_result;

static_assert(
    std::same_as<decltype(router<request, router_value_response>{}.match("GET",
                                                                         "/")),
                 router_match_result<request, router_value_response>>);
static_assert(martianlabs::doba::protocol::http::v11::contracts::router<
              router<request, router_value_response>, request,
              router_value_response>);
static_assert(!martianlabs::doba::protocol::http::v11::contracts::router<
              int, request, router_value_response>);

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] route_only_router                                          ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct route_only_router {
  template <typename Hty>
  // +=========================================================================+
  // | [>] add                                                      ( public ) |
  // +-------------------------------------------------------------------------+
  void add(std::string_view method, std::string_view path, Hty handler) {
    routes_.add(method, path, std::move(handler));
  }
  template <typename CTty, typename... Args>
  // +=========================================================================+
  // | [>] add_controller                                           ( public ) |
  // +-------------------------------------------------------------------------+
  void add_controller(Args&&... args) {
    routes_.template add_controller<CTty>(std::forward<Args>(args)...);
  }
  // +=========================================================================+
  // | [>] match                                                    ( public ) |
  // +-------------------------------------------------------------------------+
  router_match_result<request, router_value_response> match(
      std::string_view method, std::string_view path) const {
    return routes_.match(method, path);
  }
  // +=========================================================================+
  // | [>] allowed_methods                                          ( public ) |
  // +-------------------------------------------------------------------------+
  std::string allowed_methods(std::string_view path) const {
    return routes_.allowed_methods(path);
  }

 private:
  router<request, router_value_response> routes_;
};
static_assert(martianlabs::doba::protocol::http::v11::contracts::router<
              route_only_router, request, router_value_response>);

}  // namespace

// +===========================================================================+
// | [>] router selects asynchronous route forms                 ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("router selects asynchronous route forms") {
  router<request, router_value_response> value;
  value.add("GET", "/items/*",
            [](const request&, router_value_response& res) -> task<void> {
              res.value = "wildcard";
              co_return;
            });
  value.add(
      "GET", "/items/:id",
      [](const request&, router_value_response& res, int id) -> task<void> {
        res.value = std::to_string(id);
        co_return;
      });
  value.add("GET", "/items/42",
            [](const request&, router_value_response& res) -> task<void> {
              res.value = "static";
              co_return;
            });
  request req;
  router_value_response res;
  auto match = value.match("GET", "/items/42");
  DOBA_EXPECT(match.async_handler != nullptr);
  task_execution selected((*match.async_handler)(req, res));
  DOBA_EXPECT(selected.resume());
  DOBA_EXPECT(selected.done());
  DOBA_EXPECT(!selected.error());
  DOBA_EXPECT_EQUAL(res.value, "static");
  match = value.match("GET", "/items/7");
  DOBA_EXPECT(match.async_parametrized_handler != nullptr);
  std::shared_ptr<void> parameters;
  task_execution parametrized(match.async_parametrized_handler->invoke(
      req, res, "/items/7", parameters));
  DOBA_EXPECT(parametrized.resume());
  DOBA_EXPECT(parametrized.done());
  DOBA_EXPECT(!parametrized.error());
  DOBA_EXPECT_EQUAL(res.value, "7");
  match = value.match("GET", "/items/name/extra");
  DOBA_EXPECT(match.async_handler != nullptr);
  task_execution wildcard((*match.async_handler)(req, res));
  DOBA_EXPECT(wildcard.resume());
  DOBA_EXPECT(wildcard.done());
  DOBA_EXPECT(!wildcard.error());
  DOBA_EXPECT_EQUAL(res.value, "wildcard");
}

// +===========================================================================+
// | [>] asynchronous route parameters survive suspension        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("asynchronous route parameters survive suspension") {
  router<request, router_value_response> value;
  value.add("GET", "/items/:name",
            [](const request&, router_value_response& res,
               const std::string& name) -> task<void> {
              co_await martianlabs::doba::common::yield();
              res.value = name;
            });
  request req;
  router_value_response res;
  std::shared_ptr<void> parameters;
  auto match = value.match("GET", "/items/example");
  DOBA_EXPECT(match.async_parametrized_handler != nullptr);
  task_execution work(match.async_parametrized_handler->invoke(
      req, res, "/items/example", parameters));
  DOBA_EXPECT(work.resume());
  DOBA_EXPECT(!work.done());
  DOBA_EXPECT(!work.error());
  DOBA_EXPECT(res.value.empty());
  DOBA_EXPECT(work.resume());
  DOBA_EXPECT(work.done());
  DOBA_EXPECT(!work.error());
  DOBA_EXPECT_EQUAL(res.value, "example");
}

// +===========================================================================+
// | [>] router preserves precedence across execution models     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("router preserves precedence across execution models") {
  router<request, router_value_response> value;
  value.add("GET", "/items/*", [](const request&, router_value_response& res) {
    res.value = "wildcard";
  });
  value.add(
      "GET", "/items/:id",
      [](const request&, router_value_response& res, int id) -> task<void> {
        res.value = std::to_string(id);
        co_return;
      });
  value.add("GET", "/items/42", [](const request&, router_value_response& res) {
    res.value = "static";
  });
  value.add("POST", "/items/:id",
            [](const request&, router_value_response&, int) {});

  request req;
  router_value_response res;
  auto selected = value.match("GET", "/items/42");
  DOBA_EXPECT(selected.handler != nullptr);
  DOBA_EXPECT(selected.parametrized_handler == nullptr);
  DOBA_EXPECT(selected.async_handler == nullptr);
  DOBA_EXPECT(selected.async_parametrized_handler == nullptr);
  (*selected.handler)(req, res);
  DOBA_EXPECT_EQUAL(res.value, "static");
  selected = value.match("GET", "/items/7");
  DOBA_EXPECT(selected.async_parametrized_handler != nullptr);
  DOBA_EXPECT(selected.handler == nullptr);
  DOBA_EXPECT(selected.parametrized_handler == nullptr);
  DOBA_EXPECT(selected.async_handler == nullptr);
  std::shared_ptr<void> parameters;
  task_execution work(selected.async_parametrized_handler->invoke(
      req, res, "/items/7", parameters));
  DOBA_EXPECT(work.resume());
  DOBA_EXPECT(work.done());
  DOBA_EXPECT(!work.error());
  DOBA_EXPECT_EQUAL(res.value, "7");
  selected = value.match("GET", "/items/name");
  DOBA_EXPECT(selected.handler != nullptr);
  (*selected.handler)(req, res);
  DOBA_EXPECT_EQUAL(res.value, "wildcard");
  DOBA_EXPECT_EQUAL(value.allowed_methods("/items/7"), "GET, POST");
}

// +===========================================================================+
// | [>] router type is neither copyable nor movable             ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("router type is neither copyable nor movable") {
  static_assert(
      !std::is_copy_constructible_v<router<request, router_value_response>>);
  static_assert(
      !std::is_copy_assignable_v<router<request, router_value_response>>);
  static_assert(
      !std::is_move_constructible_v<router<request, router_value_response>>);
  static_assert(
      !std::is_move_assignable_v<router<request, router_value_response>>);
}

// +===========================================================================+
// | [>] match returns handler without executing it              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("match returns handler without executing it") {
  router<request, router_value_response> value;
  DOBA_EXPECT(!static_cast<bool>(value.match("GET", "/items")));
  bool invoked = false;
  value.add("GET", "/items",
            [&invoked](const request&, router_value_response& res) {
              invoked = true;
              res.value = "matched";
            });
  auto match = value.match("GET", "/items");
  DOBA_EXPECT(static_cast<bool>(match));
  DOBA_EXPECT(!invoked);
  DOBA_EXPECT(match.handler != nullptr);
  request req;
  router_value_response res;
  match.handler->operator()(req, res);
  DOBA_EXPECT(invoked);
  DOBA_EXPECT_EQUAL(res.value, "matched");
  DOBA_EXPECT(!static_cast<bool>(value.match("GET", "/Items")));
}

// +===========================================================================+
// | [>] static routes use exact path matching                   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static routes use exact path matching") {
  router<request, router_value_response> value;
  auto handler = [](const request&, router_value_response&) {};
  value.add("GET", "/assets", handler);
  DOBA_EXPECT(static_cast<bool>(value.match("GET", "/assets")));
  DOBA_EXPECT(!static_cast<bool>(value.match("GET", "/assets/a")));
}

// +===========================================================================+
// | [>] wildcard routes match their prefix                      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("wildcard routes match their prefix") {
  router<request, router_value_response> value;
  bool invoked = false;
  value.add("GET", "/assets/*",
            [&invoked](const request&, router_value_response& res) {
              invoked = true;
              res.value = "wildcard";
            });
  constexpr std::string_view matching[] = {
      "/assets/",
      "/assets/a",
      "/assets/a/b",
  };
  for (const auto path : matching) {
    auto match = value.match("GET", path);
    DOBA_EXPECT(match.handler != nullptr);
    DOBA_EXPECT(match.parametrized_handler == nullptr);
  }
  DOBA_EXPECT(!invoked);
  request req;
  router_value_response res;
  const auto selected = value.match("GET", "/assets/a");
  DOBA_EXPECT(selected.handler != nullptr);
  (*selected.handler)(req, res);
  DOBA_EXPECT(invoked);
  DOBA_EXPECT_EQUAL(res.value, "wildcard");
  DOBA_EXPECT(!static_cast<bool>(value.match("GET", "/assets")));
  DOBA_EXPECT(!static_cast<bool>(value.match("GET", "/Assets/a")));
}

// +===========================================================================+
// | [>] protected routes resist lookalike paths and methods     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("protected routes resist lookalike paths and methods") {
  router<request, router_value_response> value;
  auto handler = [](const request&, router_value_response&) {};
  value.add("GET", "/admin", handler);
  value.add("GET", "/private/*", handler);
  value.add("GET", "/user/:id",
            [](const request&, router_value_response&, int) {});
  const std::string nul_admin("/admin\0x", 7);
  const std::string_view paths[] = {
      "/admin/",   "/admin/x",  "/adminx",  "/Admin",     "/ADMIN",
      "admin",     "//admin",   "/admin ",  " /admin",    "/admin%00",
      nul_admin,   "/privatex", "/private", "/Private/a", "/privat/a",
      "private/a", "/user/1/x", "/user/",   "/user"};
  for (const auto path : paths) {
    martianlabs::doba::tests::unit::test_helper::set_context(path);
    DOBA_EXPECT(!static_cast<bool>(value.match("GET", path)));
  }
  for (const std::string_view method : {"get", "Get", "GET ", "", "HEAD"}) {
    martianlabs::doba::tests::unit::test_helper::set_context(method);
    DOBA_EXPECT(!static_cast<bool>(value.match(method, "/admin")));
  }
  DOBA_EXPECT(static_cast<bool>(value.match("GET", "/admin")));
  DOBA_EXPECT(static_cast<bool>(value.match("GET", "/private/a")));
}

// +===========================================================================+
// | [>] static routes take precedence over parametrized routes  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static routes take precedence over parametrized routes") {
  router<request, router_value_response> value;
  value.add("GET", "/items/:id",
            [](const request&, router_value_response& res, int) {
              res.value = "parametrized";
            });
  value.add("GET", "/items/42", [](const request&, router_value_response& res) {
    res.value = "static";
  });
  auto match = value.match("GET", "/items/42");
  DOBA_EXPECT(match.handler != nullptr);
  DOBA_EXPECT(match.parametrized_handler == nullptr);
  request req;
  router_value_response res;
  match.handler->operator()(req, res);
  DOBA_EXPECT_EQUAL(res.value, "static");
}

// +===========================================================================+
// | [>] route precedence ends with wildcard routes              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("route precedence ends with wildcard routes") {
  router<request, router_value_response> value;
  value.add("GET", "/items/*", [](const request&, router_value_response& res) {
    res.value = "wildcard";
  });
  value.add("GET", "/items/:id",
            [](const request&, router_value_response& res, int) {
              res.value = "parametrized";
            });
  value.add("GET", "/items/42", [](const request&, router_value_response& res) {
    res.value = "static";
  });
  request req;
  router_value_response res;
  auto match = value.match("GET", "/items/42");
  DOBA_EXPECT(match.handler != nullptr);
  match.handler->operator()(req, res);
  DOBA_EXPECT_EQUAL(res.value, "static");
  match = value.match("GET", "/items/7");
  DOBA_EXPECT(match.parametrized_handler != nullptr);
  match.parametrized_handler->invoke(req, res, "/items/7");
  DOBA_EXPECT_EQUAL(res.value, "parametrized");
  match = value.match("GET", "/items/name");
  DOBA_EXPECT(match.handler != nullptr);
  match.handler->operator()(req, res);
  DOBA_EXPECT_EQUAL(res.value, "wildcard");
}

// +===========================================================================+
// | [>] parametrized routes preserve typed registration order   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("parametrized routes preserve typed registration order") {
  router<request, router_value_response> value;
  value.add("GET", "/items/:value",
            [](const request&, router_value_response& res, int) {
              res.value = "integer";
            });
  value.add("GET", "/items/:value",
            [](const request&, router_value_response& res, std::string_view) {
              res.value = "text";
            });
  request req;
  router_value_response res;
  auto integer = value.match("GET", "/items/42");
  DOBA_EXPECT(integer.parametrized_handler != nullptr);
  integer.parametrized_handler->invoke(req, res, "/items/42");
  DOBA_EXPECT_EQUAL(res.value, "integer");
  auto text = value.match("GET", "/items/value");
  DOBA_EXPECT(text.parametrized_handler != nullptr);
  text.parametrized_handler->invoke(req, res, "/items/value");
  DOBA_EXPECT_EQUAL(res.value, "text");
}

// +===========================================================================+
// | [>] parametrized routes validate pattern and handler shape  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("parametrized routes validate pattern and handler shape") {
  router<request, router_value_response> value;
  bool threw = false;
  try {
    value.add("GET", "/items/:id",
              [](const request&, router_value_response&) {});
  } catch (const std::invalid_argument&) {
    threw = true;
  }
  DOBA_EXPECT(threw);
  threw = false;
  try {
    value.add("GET", "/items",
              [](const request&, router_value_response&, int) {});
  } catch (const std::invalid_argument&) {
    threw = true;
  }
  DOBA_EXPECT(threw);
  threw = false;
  try {
    value.add("GET",
              "/items/:", [](const request&, router_value_response&, int) {});
  } catch (const std::invalid_argument&) {
    threw = true;
  }
  DOBA_EXPECT(threw);

  value.add("GET", "/items/:id",
            [](const request&, router_value_response& res, int id) {
              res.value = std::to_string(id);
            });
  const auto selected = value.match("GET", "/items/17");
  DOBA_EXPECT(selected.parametrized_handler != nullptr);
  router_value_response res;
  selected.parametrized_handler->invoke(request{}, res, "/items/17");
  DOBA_EXPECT_EQUAL(res.value, "17");
}

// +===========================================================================+
// | [>] wildcard routes validate pattern and handler shape      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("wildcard routes validate pattern and handler shape") {
  constexpr std::string_view invalid[] = {
      "*", "/a*", "/a/*/b", "/a/**", "/a/*x",
  };
  for (const auto route : invalid) {
    router<request, router_value_response> value;
    bool threw = false;
    try {
      value.add("GET", route, [](const request&, router_value_response&) {});
    } catch (const std::invalid_argument&) {
      threw = true;
    }
    DOBA_EXPECT(threw);
  }
  router<request, router_value_response> value;
  bool threw = false;
  try {
    value.add("GET", "/items/:id/*",
              [](const request&, router_value_response&) {});
  } catch (const std::invalid_argument&) {
    threw = true;
  }
  DOBA_EXPECT(threw);
  threw = false;
  try {
    value.add("GET", "/items/*",
              [](const request&, router_value_response&, int) {});
  } catch (const std::invalid_argument&) {
    threw = true;
  }
  DOBA_EXPECT(threw);

  value.add("GET", "/items/*", [](const request&, router_value_response& res) {
    res.value = "valid wildcard";
  });
  const auto selected = value.match("GET", "/items/example");
  DOBA_EXPECT(selected.handler != nullptr);
  router_value_response res;
  (*selected.handler)(request{}, res);
  DOBA_EXPECT_EQUAL(res.value, "valid wildcard");
}

// +===========================================================================+
// | [>] match preserves first handler                           ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("match preserves first handler") {
  router<request, router_value_response> value;
  value.add("GET", "/resource", [](const request&, router_value_response& res) {
    res.value = "first";
  });
  value.add("GET", "/resource", [](const request&, router_value_response& res) {
    res.value = "second";
  });
  value.add(
      "POST", "/resource",
      [](const request&, router_value_response& res) { res.value = "post"; });
  auto get = value.match("GET", "/resource");
  auto post = value.match("POST", "/resource");
  request req;
  router_value_response res;
  DOBA_EXPECT(get.handler != nullptr);
  get.handler->operator()(req, res);
  DOBA_EXPECT_EQUAL(res.value, "first");
  DOBA_EXPECT(static_cast<bool>(post));
  DOBA_EXPECT(post.handler != nullptr);
  (*post.handler)(req, res);
  DOBA_EXPECT_EQUAL(res.value, "post");
  DOBA_EXPECT_EQUAL(value.allowed_methods("/resource"), "GET, POST");
  DOBA_EXPECT(value.allowed_methods("/missing").empty());
}

// +===========================================================================+
// | [>] allowed methods include matching parametrized routes    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("allowed methods include matching parametrized routes") {
  router<request, router_value_response> value;
  value.add("GET", "/items/:id",
            [](const request&, router_value_response&, int) {});
  value.add("POST", "/items/:name",
            [](const request&, router_value_response&, std::string_view) {});
  DOBA_EXPECT_EQUAL(value.allowed_methods("/items/42"), "GET, POST");
  DOBA_EXPECT_EQUAL(value.allowed_methods("/items/name"), "POST");
}

// +===========================================================================+
// | [>] allowed methods include matching wildcard routes        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("allowed methods include matching wildcard routes") {
  router<request, router_value_response> value;
  value.add("GET", "/assets/logo",
            [](const request&, router_value_response&) {});
  value.add("GET", "/assets/*", [](const request&, router_value_response&) {});
  value.add("POST", "/assets/:id",
            [](const request&, router_value_response&, int) {});
  value.add("DELETE", "/assets/*",
            [](const request&, router_value_response&) {});
  DOBA_EXPECT_EQUAL(value.allowed_methods("/assets/logo"), "GET, DELETE");
  DOBA_EXPECT_EQUAL(value.allowed_methods("/assets/42"), "POST, GET, DELETE");
  DOBA_EXPECT(value.allowed_methods("/assets").empty());
}

// +===========================================================================+
// | [>] noexcept handlers register and execute                  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("noexcept handlers register and execute") {
  router<request, router_value_response> value;
  value.add("GET", "/sync",
            [](const request&, router_value_response& res) noexcept {
              res.value = "sync";
            });
  value.add("GET", "/mutable/:id",
            [](const request&, router_value_response& res,
               int id) mutable noexcept { res.value = std::to_string(id); });
  request req;
  router_value_response res;
  const auto sync = value.match("GET", "/sync");
  DOBA_EXPECT(sync.handler != nullptr);
  sync.handler->operator()(req, res);
  DOBA_EXPECT_EQUAL(res.value, "sync");
  const auto mutable_sync = value.match("GET", "/mutable/42");
  DOBA_EXPECT(mutable_sync.parametrized_handler != nullptr);
  mutable_sync.parametrized_handler->invoke(req, res, "/mutable/42");
  DOBA_EXPECT_EQUAL(res.value, "42");
}

// +===========================================================================+
// | [>] registration owns method and all route pattern forms    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("registration owns method and all route pattern forms") {
  router<request, router_value_response> value;
  {
    std::string method = "GET";
    std::string fixed = "/fixed";
    std::string parameter = "/value/:id";
    std::string wildcard = "/assets/*";
    value.add(method, fixed, [](const request&, router_value_response& res) {
      res.value = "fixed";
    });
    value.add(method, parameter,
              [](const request&, router_value_response& res, int id) {
                res.value = std::to_string(id);
              });
    value.add(method, wildcard, [](const request&, router_value_response& res) {
      res.value = "wildcard";
    });
    method.assign(method.size(), 'x');
    fixed.assign(fixed.size(), 'x');
    parameter.assign(parameter.size(), 'x');
    wildcard.assign(wildcard.size(), 'x');
  }
  request req;
  router_value_response res;
  const auto fixed = value.match("GET", "/fixed");
  DOBA_EXPECT(fixed.handler != nullptr);
  fixed.handler->operator()(req, res);
  DOBA_EXPECT_EQUAL(res.value, "fixed");
  const auto parameter = value.match("GET", "/value/42");
  DOBA_EXPECT(parameter.parametrized_handler != nullptr);
  parameter.parametrized_handler->invoke(req, res, "/value/42");
  DOBA_EXPECT_EQUAL(res.value, "42");
  const auto wildcard = value.match("GET", "/assets/one");
  DOBA_EXPECT(wildcard.handler != nullptr);
  wildcard.handler->operator()(req, res);
  DOBA_EXPECT_EQUAL(res.value, "wildcard");
}

// +===========================================================================+
// | [>] invalid registration keeps existing routes              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("invalid registration preserves existing route selection") {
  router<request, router_value_response> value;
  value.add("GET", "/kept", [](const request&, router_value_response& res) {
    res.value = "kept";
  });
  for (std::string_view pattern : {"/:", "/x/*/tail", "/x/:id/*"}) {
    bool threw = false;
    try {
      value.add("GET", pattern,
                [](const request&, router_value_response& res, int) {
                  res.value = "invalid";
                });
    } catch (const std::invalid_argument&) {
      threw = true;
    }
    DOBA_EXPECT(threw);
    const auto match = value.match("GET", "/kept");
    DOBA_EXPECT(match.handler != nullptr);
    router_value_response res;
    match.handler->operator()(request{}, res);
    DOBA_EXPECT_EQUAL(res.value, "kept");
    DOBA_EXPECT_EQUAL(value.allowed_methods("/kept"), "GET");
  }
}

namespace {
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] controller_probe                                            ( class ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
class controller_probe {
 public:
  // +=========================================================================+
  // | [>] CONSTRUCTORs/DESTRUCTORs                                 ( public ) |
  // +-------------------------------------------------------------------------+
  controller_probe(std::string prefix, int& alive)
      : prefix_(std::move(prefix)), alive_(alive) {
    alive_++;
  }
  controller_probe(const controller_probe&) = delete;
  controller_probe(controller_probe&&) = delete;
  ~controller_probe() { alive_--; }
  // +=========================================================================+
  // | [>] register_routes                                          ( public ) |
  // +-------------------------------------------------------------------------+
  template <typename Rty>
  void register_routes(Rty& routes) {
    routes.add("GET", prefix_ + "/count", &controller_probe::count);
    routes.add("GET", prefix_ + "/value/:id", &controller_probe::value);
    routes.add("GET", prefix_ + "/wild/*", &controller_probe::value_zero);
  }
  // +=========================================================================+
  // | [>] count                                                    ( public ) |
  // +-------------------------------------------------------------------------+
  void count(const request&, router_value_response& res) {
    res.value = std::to_string(++count_);
  }
  // +=========================================================================+
  // | [>] value                                                    ( public ) |
  // +-------------------------------------------------------------------------+
  void value(const request&, router_value_response& res,
             int id) const noexcept {
    res.value = std::to_string(count_ + id);
  }
  // +=========================================================================+
  // | [>] value_zero                                               ( public ) |
  // +-------------------------------------------------------------------------+
  void value_zero(const request&, router_value_response& res) const {
    res.value = prefix_;
  }

 private:
  // +=========================================================================+
  // | [>] ATTRIBUTEs                                              ( private ) |
  // +-------------------------------------------------------------------------+
  std::string prefix_;
  int& alive_;
  int count_{0};
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] failing_controller                                         ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct failing_controller {
  // +=========================================================================+
  // | [>] CONSTRUCTORs/DESTRUCTORs                                 ( public ) |
  // +-------------------------------------------------------------------------+
  explicit failing_controller(int mode, int& alive)
      : mode_(mode), alive_(alive) {
    if (mode == 0) throw std::runtime_error("constructor");
    alive_++;
  }
  ~failing_controller() { alive_--; }
  // +=========================================================================+
  // | [>] register_routes                                          ( public ) |
  // +-------------------------------------------------------------------------+
  template <typename Rty>
  void register_routes(Rty& routes) {
    if (mode_ == 1) return;
    routes.add("GET", "/new", &failing_controller::get);
    routes.add("POST", "/new", &failing_controller::get);
    routes.add("GET", "/new/:id", &failing_controller::typed);
    routes.add("GET", "/new/*", &failing_controller::get);
    routes.add("POST", "/new/:id", &failing_controller::typed);
    routes.add("POST", "/new/*", &failing_controller::get);
    routes.add("GET", "/invalid/:id", &failing_controller::get);
  }
  // +=========================================================================+
  // | [>] get                                                      ( public ) |
  // +-------------------------------------------------------------------------+
  void get(const request&, router_value_response&) {}
  // +=========================================================================+
  // | [>] typed                                                    ( public ) |
  // +-------------------------------------------------------------------------+
  void typed(const request&, router_value_response&, int) {}
  // +=========================================================================+
  // | [>] ATTRIBUTEs                                               ( public ) |
  // +-------------------------------------------------------------------------+
  int mode_;
  int& alive_;
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] staged_controller                                          ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct staged_controller {
  // +=========================================================================+
  // | [>] ATTRIBUTEs                                               ( public ) |
  // +-------------------------------------------------------------------------+
  router<request, router_value_response>& owner;
  bool& detached;
  // +=========================================================================+
  // | [>] register_routes                                          ( public ) |
  // +-------------------------------------------------------------------------+
  template <typename Rty>
  void register_routes(Rty& routes) {
    routes.add("GET", "/staged", &staged_controller::get);
    detached = !owner.match("GET", "/staged");
  }
  // +=========================================================================+
  // | [>] get                                                      ( public ) |
  // +-------------------------------------------------------------------------+
  void get(const request&, router_value_response& res) { res.value = "staged"; }
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] async_controller                                           ( struct ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct async_controller {
  template <typename Rty>
  // +=========================================================================+
  // | [>] register_routes                                          ( public ) |
  // +-------------------------------------------------------------------------+
  void register_routes(Rty& routes) {
    routes.add("GET", "/async/:id", &async_controller::get);
  }
  // +=========================================================================+
  // | [>] get                                                      ( public ) |
  // +-------------------------------------------------------------------------+
  task<void> get(const request&, router_value_response& res, int id) {
    res.value = std::to_string(id);
    co_return;
  }
};
}  // namespace

// +===========================================================================+
// | [>] controllers share one instance per registration         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("controllers share one instance per registration") {
  int alive = 0;
  {
    router<request, router_value_response> value;
    value.add_controller<controller_probe>("/a", alive);
    value.add_controller<controller_probe>("/b", alive);
    DOBA_EXPECT_EQUAL(alive, 2);
    auto count = value.match("GET", "/a/count");
    router_value_response res;
    DOBA_EXPECT(count.handler != nullptr);
    count.handler->operator()({}, res);
    DOBA_EXPECT_EQUAL(res.value, "1");
    DOBA_EXPECT(count.handler != nullptr);
    count.handler->operator()({}, res);
    DOBA_EXPECT_EQUAL(res.value, "2");
    auto typed = value.match("GET", "/a/value/40");
    DOBA_EXPECT(typed.parametrized_handler != nullptr);
    typed.parametrized_handler->invoke({}, res, "/a/value/40");
    DOBA_EXPECT_EQUAL(res.value, "42");
    const auto other = value.match("GET", "/b/count");
    DOBA_EXPECT(other.handler != nullptr);
    (*other.handler)({}, res);
    DOBA_EXPECT_EQUAL(res.value, "1");
    const auto wildcard = value.match("GET", "/a/wild/x");
    DOBA_EXPECT(wildcard.handler != nullptr);
    (*wildcard.handler)({}, res);
    DOBA_EXPECT_EQUAL(res.value, "/a");
  }
  DOBA_EXPECT_EQUAL(alive, 0);
}

// +===========================================================================+
// | [>] controller registers an asynchronous parametrized route ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("controller registers an asynchronous parametrized route") {
  router<request, router_value_response> value;
  value.add_controller<async_controller>();
  auto match = value.match("GET", "/async/7");
  DOBA_EXPECT(match.async_parametrized_handler != nullptr);
  request req;
  router_value_response res;
  std::shared_ptr<void> parameters;
  task_execution work(match.async_parametrized_handler->invoke(
      req, res, "/async/7", parameters));
  DOBA_EXPECT(work.resume());
  DOBA_EXPECT(work.done());
  DOBA_EXPECT(!work.error());
  DOBA_EXPECT_EQUAL(res.value, "7");
}

// +===========================================================================+
// | [>] controller routes are staged before registration        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("controller routes are staged before registration") {
  router<request, router_value_response> value;
  bool detached = false;
  value.add_controller<staged_controller>(value, detached);
  DOBA_EXPECT(detached);
  const auto selected = value.match("GET", "/staged");
  DOBA_EXPECT(selected.handler != nullptr);
  router_value_response res;
  (*selected.handler)(request{}, res);
  DOBA_EXPECT_EQUAL(res.value, "staged");
}

// +===========================================================================+
// | [>] controller rollback covers every route type             ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("controller registration rolls back every route category") {
  router<request, router_value_response> value;
  value.add("GET", "/old", [](const request&, router_value_response& res) {
    res.value = "old";
  });
  value.add("GET", "/old/:id",
            [](const request&, router_value_response& res, int) {
              res.value = "typed";
            });
  value.add("GET", "/old/*", [](const request&, router_value_response& res) {
    res.value = "wild";
  });
  int alive = 0;
  for (int mode : {0, 1, 2}) {
    bool threw = false;
    try {
      value.add_controller<failing_controller>(mode, alive);
    } catch (const std::invalid_argument&) {
      threw = mode != 0;
    } catch (const std::runtime_error& error) {
      threw = mode == 0 && std::string_view(error.what()) == "constructor";
    }
    DOBA_EXPECT(threw);
    DOBA_EXPECT_EQUAL(alive, 0);
    DOBA_EXPECT(!value.match("GET", "/new"));
    DOBA_EXPECT(!value.match("POST", "/new"));
    DOBA_EXPECT(!value.match("GET", "/new/42"));
    DOBA_EXPECT(!value.match("POST", "/new/x"));
    DOBA_EXPECT_EQUAL(value.allowed_methods("/new/42"), "");
    router_value_response res;
    const auto fixed = value.match("GET", "/old");
    DOBA_EXPECT(fixed.handler != nullptr);
    (*fixed.handler)({}, res);
    DOBA_EXPECT_EQUAL(res.value, "old");
    const auto typed = value.match("GET", "/old/42");
    DOBA_EXPECT(typed.parametrized_handler != nullptr);
    typed.parametrized_handler->invoke({}, res, "/old/42");
    DOBA_EXPECT_EQUAL(res.value, "typed");
    const auto wildcard = value.match("GET", "/old/x");
    DOBA_EXPECT(wildcard.handler != nullptr);
    (*wildcard.handler)({}, res);
    DOBA_EXPECT_EQUAL(res.value, "wild");
    DOBA_EXPECT_EQUAL(value.allowed_methods("/old/42"), "GET");
  }
}

// +===========================================================================+
// | [>] router associates authentication with selected route    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("router associates authentication with selected route only") {
  namespace auth = martianlabs::doba::protocol::http::auth;
  router<request, router_value_response> routes;
  int wildcard_checks = 0;
  int parameter_checks = 0;
  int static_checks = 0;
  request req{17};
  const request* seen = nullptr;
  routes.add(
      "GET", "/items/*", [](const request&, router_value_response&) {},
      [&](const request& supplied) -> auth::authentication_result {
        wildcard_checks++;
        seen = &supplied;
        return {auth::authentication_status::kUnauthenticated, "Custom"};
      });
  routes.add("GET", "/items/public",
             [](const request&, router_value_response&) {});
  routes.add(
      "GET", "/items/:id",
      [](const request&, router_value_response&, int) -> task<void> {
        co_return;
      },
      [&](const request& supplied) -> auth::authentication_result {
        parameter_checks++;
        seen = &supplied;
        return {auth::authentication_status::kForbidden, "Typed"};
      });
  routes.add(
      "GET", "/items/private", [](const request&, router_value_response&) {},
      [&](const request& supplied) -> auth::authentication_result {
        static_checks++;
        seen = &supplied;
        return {auth::authentication_status::kAccepted, {}};
      });
  const auto selected = routes.match("GET", "/items/public");
  DOBA_EXPECT(selected.handler != nullptr);
  DOBA_EXPECT(selected.authenticate && !*selected.authenticate);
  const auto wildcard = routes.match("GET", "/items/unknown");
  DOBA_EXPECT(wildcard.handler != nullptr);
  DOBA_EXPECT(wildcard.authenticate && *wildcard.authenticate);
  const auto parameter = routes.match("GET", "/items/7");
  DOBA_EXPECT(parameter.async_parametrized_handler != nullptr);
  DOBA_EXPECT(parameter.authenticate && *parameter.authenticate);
  const auto fixed = routes.match("GET", "/items/private");
  DOBA_EXPECT(fixed.handler != nullptr);
  DOBA_EXPECT(fixed.authenticate && *fixed.authenticate);
  const auto missing = routes.match("POST", "/items/7");
  DOBA_EXPECT(!static_cast<bool>(missing));
  DOBA_EXPECT(missing.authenticate == nullptr);
  DOBA_EXPECT_EQUAL(wildcard_checks + parameter_checks + static_checks, 0);
  const auto wildcard_result = (*wildcard.authenticate)(req);
  DOBA_EXPECT(wildcard_result.status ==
              auth::authentication_status::kUnauthenticated);
  DOBA_EXPECT_EQUAL(wildcard_result.challenge, "Custom");
  DOBA_EXPECT(seen == &req);
  DOBA_EXPECT_EQUAL(wildcard_checks, 1);
  DOBA_EXPECT_EQUAL(parameter_checks + static_checks, 0);
  const auto parameter_result = (*parameter.authenticate)(req);
  DOBA_EXPECT(parameter_result.status ==
              auth::authentication_status::kForbidden);
  DOBA_EXPECT_EQUAL(parameter_result.challenge, "Typed");
  DOBA_EXPECT(seen == &req);
  DOBA_EXPECT_EQUAL(parameter_checks, 1);
  DOBA_EXPECT_EQUAL(wildcard_checks, 1);
  DOBA_EXPECT_EQUAL(static_checks, 0);
  const auto fixed_result = (*fixed.authenticate)(req);
  DOBA_EXPECT(fixed_result.status == auth::authentication_status::kAccepted);
  DOBA_EXPECT(fixed_result.challenge.empty());
  DOBA_EXPECT(seen == &req);
  DOBA_EXPECT_EQUAL(static_checks, 1);
  DOBA_EXPECT_EQUAL(parameter_checks, 1);
  DOBA_EXPECT_EQUAL(wildcard_checks, 1);
}
