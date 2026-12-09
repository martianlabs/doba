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

#include <system_error>
#include <vector>

#include "platform.h"
#include "test_helper.h"

namespace {
// +===========================================================================+
// | [>] registration                                               ( struct ) |
// +---------------------------------------------------------------------------+
struct registration {
  PHANDLER_ROUTINE handler;
  BOOL add;
};
std::vector<registration> calls;
bool fail_install = false;
bool callback_results = true;
DWORD event = CTRL_C_EVENT;

// +===========================================================================+
// | [>] control                                                  ( function ) |
// +---------------------------------------------------------------------------+
BOOL WINAPI control(PHANDLER_ROUTINE handler, BOOL add) {
  calls.push_back({handler, add});
  if (!add) return TRUE;
  if (fail_install) {
    SetLastError(ERROR_ACCESS_DENIED);
    return FALSE;
  }
  callback_results &= handler(CTRL_CLOSE_EVENT) == FALSE;
  callback_results &= handler(CTRL_LOGOFF_EVENT) == FALSE;
  callback_results &= handler(CTRL_SHUTDOWN_EVENT) == FALSE;
  callback_results &= handler(event) == TRUE;
  return TRUE;
}
}  // namespace

// This executable checks the native API contract without sending console
// events to the test runner or any process sharing its console.
#define SetConsoleCtrlHandler control
#include "common/signaler_windows.h"
#undef SetConsoleCtrlHandler

// +===========================================================================+
// | [>] signaler unregisters the same console callback after    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("signaler unregisters the same console callback after either event") {
  fail_install = false;
  callback_results = true;
  for (const DWORD selected : {DWORD{CTRL_C_EVENT}, DWORD{CTRL_BREAK_EVENT}}) {
    event = selected;
    calls.clear();
    martianlabs::doba::common::signaler::wait();
    DOBA_EXPECT(callback_results);
    DOBA_EXPECT_EQUAL(calls.size(), 2);
    DOBA_EXPECT(calls[0].handler != nullptr);
    DOBA_EXPECT_EQUAL(calls[0].add, TRUE);
    DOBA_EXPECT_EQUAL(calls[1].add, FALSE);
    DOBA_EXPECT_EQUAL(calls[0].handler, calls[1].handler);
  }
}

// +===========================================================================+
// | [>] signaler reports console registration failure and       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("signaler reports console registration failure and permits retry") {
  fail_install = true;
  calls.clear();
  bool rejected = false;
  try {
    martianlabs::doba::common::signaler::wait();
  } catch (const std::system_error& error) {
    rejected = error.code() ==
               std::error_code(ERROR_ACCESS_DENIED, std::system_category());
  }
  fail_install = false;
  DOBA_EXPECT(rejected);
  DOBA_EXPECT_EQUAL(calls.size(), 1);
  DOBA_EXPECT_EQUAL(calls[0].add, TRUE);
  calls.clear();
  callback_results = true;
  event = CTRL_C_EVENT;
  martianlabs::doba::common::signaler::wait();
  DOBA_EXPECT(callback_results);
  DOBA_EXPECT_EQUAL(calls.size(), 2);
  DOBA_EXPECT_EQUAL(calls[1].add, FALSE);
}
