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

#include <unistd.h>

#include <chrono>
#include <csignal>
#include <initializer_list>
#include <thread>

#include "common/signaler.h"
#include "test_helper.h"

namespace {
volatile std::sig_atomic_t interrupts = 0;
volatile std::sig_atomic_t terminations = 0;

// +===========================================================================+
// | [>] previous_interrupt                                       ( function ) |
// +---------------------------------------------------------------------------+
void previous_interrupt(int) { interrupts = 1; }
// +===========================================================================+
// | [>] previous_terminate                                       ( function ) |
// +---------------------------------------------------------------------------+
void previous_terminate(int) { terminations = 1; }

// This executable owns its signals. Readiness is observed through the
// native handlers, rather than assuming a sleep gave wait() enough time.
// +===========================================================================+
// | [>] exercise_wait                                            ( function ) |
// +---------------------------------------------------------------------------+
int exercise_wait(int event) {
  if (std::signal(SIGINT, previous_interrupt) == SIG_ERR ||
      std::signal(SIGTERM, previous_terminate) == SIG_ERR)
    return 10;
  for (int cycle = 0; cycle < 2; ++cycle) {
    std::jthread sender([event] {
      const auto deadline =
          std::chrono::steady_clock::now() + std::chrono::seconds(2);
      while (std::chrono::steady_clock::now() < deadline) {
        struct sigaction interrupt{}, terminate{};
        if (sigaction(SIGINT, nullptr, &interrupt) != 0 ||
            sigaction(SIGTERM, nullptr, &terminate) != 0)
          _exit(11);
        if (interrupt.sa_handler != previous_interrupt &&
            terminate.sa_handler != previous_terminate) {
          if (kill(getpid(), event) != 0) _exit(12);
          return;
        }
        std::this_thread::yield();
      }
      _exit(13);
    });
    martianlabs::doba::common::signaler::wait();
    sender.join();
    struct sigaction interrupt{}, terminate{};
    if (sigaction(SIGINT, nullptr, &interrupt) != 0 ||
        sigaction(SIGTERM, nullptr, &terminate) != 0)
      return 14;
    if (interrupt.sa_handler != previous_interrupt ||
        terminate.sa_handler != previous_terminate)
      return 15;
    interrupts = 0;
    terminations = 0;
    if (raise(SIGINT) != 0 || raise(SIGTERM) != 0) return 16;
    if (interrupts != 1 || terminations != 1) return 17;
  }
  return 0;
}
}  // namespace

// +===========================================================================+
// | [>] signaler waits for either native signal and restores    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "signaler waits for either native signal and restores both handlers") {
  for (const int event : {SIGINT, SIGTERM}) {
    DOBA_EXPECT_EQUAL(exercise_wait(event), 0);
  }
}
