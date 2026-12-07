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

#include "common/task_execution.h"
#include "protocol/http/common/router_handler_parametrized_async.h"
#include "router_empty_request.h"
#include "router_value_response.h"
#include "test_helper.h"

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] router_handler_parametrized_async_tests                ( test-suite ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
namespace {
using martianlabs::doba::common::task;
using martianlabs::doba::common::task_execution;
using martianlabs::doba::protocol::http::detail::
    make_router_handler_parametrized_async;
using martianlabs::doba::protocol::http::detail::
    router_handler_parametrized_async;
using martianlabs::doba::tests::unit::router_empty_request;
using martianlabs::doba::tests::unit::router_value_response;
}  // namespace

// +===========================================================================+
// | [>] asynchronous parametrized handler matches and invokes   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("asynchronous parametrized handler matches and invokes") {
  int calls = 0;
  const router_empty_request* seen_request = nullptr;
  router_value_response* seen_response = nullptr;
  auto handler =
      make_router_handler_parametrized_async<router_empty_request,
                                             router_value_response, int>(
          "/items/:id",
          [&](const router_empty_request& req, router_value_response& res,
              int id) -> task<void> {
            calls++;
            seen_request = &req;
            seen_response = &res;
            res.value = std::to_string(id);
            co_return;
          });
  static_assert(
      std::same_as<decltype(handler),
                   router_handler_parametrized_async<router_empty_request,
                                                     router_value_response>>);
  DOBA_EXPECT(handler.matches("/items/42"));
  DOBA_EXPECT_EQUAL(calls, 0);
  router_empty_request req;
  router_value_response res;
  for (const auto path :
       {"/items/value", "/items", "/other/42", "/items/42/extra"}) {
    DOBA_EXPECT(!handler.matches(path));
    std::shared_ptr<void> invalid_parameters;
    bool threw = false;
    try {
      auto invalid = handler.invoke(req, res, path, invalid_parameters);
      (void)invalid;
    } catch (const std::runtime_error& error) {
      const bool bad_number = std::string_view(path) == "/items/value";
      threw = std::string_view(error.what()) ==
              (bad_number ? "The route parameters could not be parsed"
                          : "The route parameters could not be extracted");
    }
    DOBA_EXPECT(threw);
    DOBA_EXPECT_EQUAL(calls, 0);
  }
  std::shared_ptr<void> parameters;
  task_execution work(handler.invoke(req, res, "/items/42", parameters));
  DOBA_EXPECT_EQUAL(calls, 0);
  DOBA_EXPECT(work.resume());
  DOBA_EXPECT(work.done());
  DOBA_EXPECT(!work.error());
  DOBA_EXPECT_EQUAL(res.value, "42");
  DOBA_EXPECT_EQUAL(calls, 1);
  DOBA_EXPECT(seen_request == &req);
  DOBA_EXPECT(seen_response == &res);

  // Two suspended invocations retain their own converted strings.
  int started = 0;
  int finished = 0;
  auto suspended = make_router_handler_parametrized_async<
      router_empty_request, router_value_response, std::string>(
      "/names/:name",
      [&](const router_empty_request&, router_value_response& out,
          const std::string& name) -> task<void> {
        started++;
        co_await martianlabs::doba::common::yield();
        out.value = name;
        finished++;
      });
  std::string first_path = "/names/first";
  std::string second_path = "/names/second";
  router_value_response first_response, second_response;
  std::shared_ptr<void> first_parameters, second_parameters;
  task_execution first(
      suspended.invoke(req, first_response, first_path, first_parameters));
  task_execution second(
      suspended.invoke(req, second_response, second_path, second_parameters));
  DOBA_EXPECT_EQUAL(started, 0);
  DOBA_EXPECT(first.resume());
  DOBA_EXPECT(!first.done());
  DOBA_EXPECT(!first.error());
  DOBA_EXPECT(second.resume());
  DOBA_EXPECT(!second.done());
  DOBA_EXPECT(!second.error());
  DOBA_EXPECT_EQUAL(started, 2);
  DOBA_EXPECT_EQUAL(finished, 0);
  first_path.assign(first_path.size(), 'x');
  second_path.assign(second_path.size(), 'y');
  DOBA_EXPECT(second.resume());
  DOBA_EXPECT(second.done());
  DOBA_EXPECT(!second.error());
  DOBA_EXPECT(first.resume());
  DOBA_EXPECT(first.done());
  DOBA_EXPECT(!first.error());
  DOBA_EXPECT_EQUAL(finished, 2);
  DOBA_EXPECT_EQUAL(first_response.value, "first");
  DOBA_EXPECT_EQUAL(second_response.value, "second");
}
