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

#include <chrono>
#include <exception>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "common/task_execution.h"
#include "test_helper.h"

namespace {
using namespace martianlabs::doba::common;
// +===========================================================================+
// | [>] child                                                    ( function ) |
// +---------------------------------------------------------------------------+
task<> child(std::vector<int>& events, std::shared_ptr<int> token) {
  (void)token;
  events.push_back(1);
  co_await yield();
  events.push_back(2);
  co_await sleep_for(std::chrono::hours(1));
  events.push_back(3);
  throw std::runtime_error("child");
}
// +===========================================================================+
// | [>] parent                                                   ( function ) |
// +---------------------------------------------------------------------------+
task<> parent(std::vector<int>& events, std::shared_ptr<int> token) {
  try {
    co_await child(events, std::move(token));
  } catch (const std::runtime_error&) {
    events.push_back(4);
  }
  co_await yield();
  events.push_back(5);
}
// +===========================================================================+
// | [>] uncaught                                                 ( function ) |
// +---------------------------------------------------------------------------+
task<> uncaught() {
  std::vector<int> events;
  co_await child(events, {});
}
}  // namespace

// +===========================================================================+
// | [>] nested tasks resume the suspended child then continue   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("nested tasks resume the suspended child then continue the parent") {
  std::vector<int> events;
  auto token = std::make_shared<int>();
  task_execution work(parent(events, token));
  DOBA_EXPECT(work.resume());
  DOBA_EXPECT(events == std::vector<int>{1});
  DOBA_EXPECT(work.resume());
  DOBA_EXPECT(events == (std::vector<int>{1, 2}));
  DOBA_EXPECT(!work.resume());
  DOBA_EXPECT(work.deadline().has_value());
  DOBA_EXPECT(work.resume(*work.deadline()));
  DOBA_EXPECT(events == (std::vector<int>{1, 2, 3, 4}));
  DOBA_EXPECT(work.resume());
  DOBA_EXPECT(events == (std::vector<int>{1, 2, 3, 4, 5}));
  DOBA_EXPECT(work.done());
  DOBA_EXPECT(!work.error());
  DOBA_EXPECT_EQUAL(token.use_count(), 1);
}

// +===========================================================================+
// | [>] cancelling a parent destroys its suspended child        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("cancelling a parent destroys its suspended child") {
  std::vector<int> events;
  auto token = std::make_shared<int>();
  task_execution work(parent(events, token));
  DOBA_EXPECT(work.resume());
  DOBA_EXPECT_EQUAL(token.use_count(), 2);
  work.cancel();
  DOBA_EXPECT_EQUAL(token.use_count(), 1);
  DOBA_EXPECT(events == std::vector<int>{1});
}

// +===========================================================================+
// | [>] uncaught nested exceptions reach the execution owner    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("uncaught nested exceptions reach the execution owner") {
  task_execution work(uncaught());
  DOBA_EXPECT(work.resume());
  DOBA_EXPECT(work.resume());
  DOBA_EXPECT(work.deadline().has_value());
  DOBA_EXPECT(work.resume(*work.deadline()));
  DOBA_EXPECT(work.done());
  DOBA_EXPECT(work.error() != nullptr);
  bool caught = false;
  try {
    std::rethrow_exception(work.error());
  } catch (const std::runtime_error& error) {
    caught = std::string_view(error.what()) == "child";
  }
  DOBA_EXPECT(caught);
}
