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

#ifndef martianlabs_doba_common_task_execution_h
#define martianlabs_doba_common_task_execution_h

#include <chrono>
#include <exception>
#include <optional>
#include <stdexcept>
#include <utility>

#include "common/task.h"

namespace martianlabs::doba::common {
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] task_execution                                              ( class ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
class task_execution {
 public:
  // +=========================================================================+
  // | [>] USINGs                                                   ( public ) |
  // +-------------------------------------------------------------------------+
  using clock = std::chrono::steady_clock;
  // +=========================================================================+
  // | [>] CONSTRUCTORs/DESTRUCTORs                                 ( public ) |
  // +-------------------------------------------------------------------------+
  explicit task_execution(task<void> value)
      : handle_{std::move(value).release()} {
    if (!handle_) {
      throw std::invalid_argument("Empty task");
    }
    auto& promise = handle_.promise();
    promise.scheduler = {this,
                         [](void* owner, std::coroutine_handle<> active,
                            clock::time_point due, bool sleeping) noexcept {
                           auto& self = *static_cast<task_execution*>(owner);
                           self.active_ = active;
                           if (sleeping) {
                             self.deadline_ = due;
                             self.state_ = state::kSleeping;
                           } else {
                             self.state_ = state::kReady;
                           }
                         }};
    active_ = handle_;
  }
  task_execution(const task_execution&) = delete;
  task_execution(task_execution&&) = delete;
  ~task_execution() { cancel(); }
  // +=========================================================================+
  // | [>] OPERATORs                                                ( public ) |
  // +-------------------------------------------------------------------------+
  task_execution& operator=(const task_execution&) = delete;
  task_execution& operator=(task_execution&&) = delete;
  // +=========================================================================+
  // | [>] resume                                                   ( public ) |
  // +-------------------------------------------------------------------------+
  bool resume(clock::time_point now = clock::now()) {
    // Do not inspect a coroutine handle while its body is executing.
    if ((state_ != state::kReady &&
         (state_ != state::kSleeping || now < deadline_)) ||
        done()) {
      return false;
    }
    state_ = state::kRunning;
    active_.resume();
    return true;
  }
  // +=========================================================================+
  // | [>] cancel                                                   ( public ) |
  // +-------------------------------------------------------------------------+
  void cancel() noexcept {
    state_ = state::kRunning;
    active_ = {};
    if (auto handle = std::exchange(handle_, {})) {
      handle.destroy();
    }
  }
  // +=========================================================================+
  // | [>] done                                                     ( public ) |
  // +-------------------------------------------------------------------------+
  bool done() const noexcept { return !handle_ || handle_.done(); }
  // +=========================================================================+
  // | [>] ready                                                    ( public ) |
  // +-------------------------------------------------------------------------+
  bool ready() const noexcept { return state_ == state::kReady; }
  // +=========================================================================+
  // | [>] deadline                                                 ( public ) |
  // +-------------------------------------------------------------------------+
  std::optional<clock::time_point> deadline() const noexcept {
    return state_ == state::kSleeping ? std::optional{deadline_} : std::nullopt;
  }
  // +=========================================================================+
  // | [>] error                                                    ( public ) |
  // +-------------------------------------------------------------------------+
  std::exception_ptr error() const noexcept {
    return handle_ && handle_.done() ? handle_.promise().error : nullptr;
  }

 private:
  // +=========================================================================+
  // | [>] ATTRIBUTEs                                              ( private ) |
  // +-------------------------------------------------------------------------+
  task<void>::handle_type handle_;
  std::coroutine_handle<> active_{};
  // Readiness and a sleeping deadline are mutually exclusive. Keeping one
  // state avoids a second flag and preserves the original execution size.
  // +=========================================================================+
  // | [>] state                                                ( enum-class ) |
  // +-------------------------------------------------------------------------+
  enum class state : unsigned char { kReady, kRunning, kSleeping };
  clock::time_point deadline_{};
  state state_{state::kReady};
};
}  // namespace martianlabs::doba::common

#endif
