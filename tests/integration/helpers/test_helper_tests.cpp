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

#include <chrono>
#include <initializer_list>
#include <string>

#include "test_helper.h"
#include "test_helper_process.h"

namespace {
using martianlabs::doba::tests::test_helper_result;
using martianlabs::doba::tests::integration::test_helper;
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] run_probe                                                ( function ) |
// +---------------------------------------------------------------------------+
// | Keep probe output as the assertion context.                               |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
test_helper_result run_probe(
    std::initializer_list<const char*> arguments,
    std::chrono::milliseconds timeout = std::chrono::seconds(3)) {
  auto result = martianlabs::doba::tests::run_test_helper(arguments, timeout);
  test_helper::set_context(result.output);
  return result;
}
}  // namespace

// +===========================================================================+
// | [>] listing does not execute tests                          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("listing does not execute tests") {
  const auto result = run_probe({"--list"});
  DOBA_EXPECT(!result.timed_out);
  DOBA_EXPECT_EQUAL(result.exit_code, 0);
  DOBA_EXPECT(result.output.find("probe passes") != std::string::npos);
  DOBA_EXPECT(result.output.find("probe body") == std::string::npos);
}

// +===========================================================================+
// | [>] file and name filters select one test                   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("file and name filters select one test") {
  const auto result =
      run_probe({"--file", "test_helper_probe.cpp", "--name", "probe passes"});
  DOBA_EXPECT(!result.timed_out);
  DOBA_EXPECT_EQUAL(result.exit_code, 0);
  DOBA_EXPECT(result.output.find("probe body") != std::string::npos);
  DOBA_EXPECT(result.output.find("running 1 integration tests") !=
              std::string::npos);
  DOBA_EXPECT(result.output.find("probe passes passed") != std::string::npos);
  DOBA_EXPECT(result.output.find("probe continued") == std::string::npos);
}

// +===========================================================================+
// | [>] unmatched filter reports an error                       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("unmatched filter reports an error") {
  const auto result = run_probe({"--name", "nonexistent"});
  DOBA_EXPECT(!result.timed_out);
  DOBA_EXPECT_EQUAL(result.exit_code, 2);
  DOBA_EXPECT(result.output.find("No tests matched") != std::string::npos);
}

// +===========================================================================+
// | [>] assertion failure reports expression and location       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("assertion failure reports expression and location") {
  const auto result = run_probe({"--name", "probe assertion fails"});
  DOBA_EXPECT(!result.timed_out);
  DOBA_EXPECT_EQUAL(result.exit_code, 1);
  DOBA_EXPECT(result.output.find("2 + 2 == 5") != std::string::npos);
  DOBA_EXPECT(result.output.find("probe assertion fails failed") !=
              std::string::npos);
  DOBA_EXPECT(result.output.find("1 test(s) failed") != std::string::npos);
  const std::string marker{"test_helper_probe.cpp:"};
  const auto location = result.output.find(marker);
  DOBA_EXPECT(location != std::string::npos);
  const auto line = location + marker.size();
  DOBA_EXPECT(line < result.output.size());
  DOBA_EXPECT(result.output[line] >= '0' && result.output[line] <= '9');
}

// +===========================================================================+
// | [>] standard exception reports its message                  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("standard exception reports its message") {
  const auto result = run_probe({"--name", "probe standard exception"});
  DOBA_EXPECT(!result.timed_out);
  DOBA_EXPECT_EQUAL(result.exit_code, 1);
  DOBA_EXPECT(result.output.find("probe standard error") != std::string::npos);
}

// +===========================================================================+
// | [>] unknown exception reports an error                      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("unknown exception reports an error") {
  const auto result = run_probe({"--name", "probe unknown exception"});
  DOBA_EXPECT(!result.timed_out);
  DOBA_EXPECT_EQUAL(result.exit_code, 1);
  DOBA_EXPECT(result.output.find("Unknown exception") != std::string::npos);
}

// +===========================================================================+
// | [>] execution continues after failed tests                  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("execution continues after failed tests") {
  const auto result = run_probe(
      {"--file", "test_helper_probe.cpp", "--exclude", "probe blocks"});
  DOBA_EXPECT(!result.timed_out);
  DOBA_EXPECT_EQUAL(result.exit_code, 1);
  DOBA_EXPECT(result.output.find("probe continued") != std::string::npos);
}

// +===========================================================================+
// | [>] unknown argument reports an error                       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("unknown argument reports an error") {
  const auto result = run_probe({"--unknown"});
  DOBA_EXPECT(!result.timed_out);
  DOBA_EXPECT_EQUAL(result.exit_code, 2);
  DOBA_EXPECT(result.output.find("Invalid test arguments") !=
              std::string::npos);
}

// +===========================================================================+
// | [>] assertion failure reports row context                   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("assertion failure reports row context") {
  const auto result = run_probe({"--name", "probe row context"});
  DOBA_EXPECT(!result.timed_out);
  DOBA_EXPECT_EQUAL(result.exit_code, 1);
  DOBA_EXPECT(result.output.find("case: row 7: input=invalid") !=
              std::string::npos);
}

// +===========================================================================+
// | [>] blocked test is identified before timeout               ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("blocked test is identified before timeout") {
  const auto result =
      run_probe({"--name", "probe blocks"}, std::chrono::seconds(1));
  DOBA_EXPECT(result.timed_out);
  const auto name = result.output.find(" - probe blocks");
  DOBA_EXPECT(name != std::string::npos);
  const auto line = result.output.rfind('\n', name);
  const auto start = line == std::string::npos ? 0 : line + 1;
  DOBA_EXPECT_EQUAL(result.output.compare(start, 8, "running "), 0);
}

// +===========================================================================+
// | [>] watchdog exits blocked cleanup with test identity       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("watchdog exits blocked cleanup with test identity") {
  const auto result =
      run_probe({"--name", "probe blocks", "--timeout-ms", "50"});
  DOBA_EXPECT(!result.timed_out);
  DOBA_EXPECT_EQUAL(result.exit_code, 124);
  DOBA_EXPECT(result.output.find("probe blocked cleanup") != std::string::npos);
  DOBA_EXPECT(result.output.find("Test timeout after 50 ms:") !=
              std::string::npos);
  DOBA_EXPECT(result.output.find(" - probe blocks") != std::string::npos);
}

// +===========================================================================+
// | [>] watchdog rejects invalid timeout arguments              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("watchdog rejects invalid timeout arguments") {
  for (const char* timeout : {"0", "-1", "invalid", "3600001"}) {
    const auto result =
        run_probe({"--name", "probe passes", "--timeout-ms", timeout});
    DOBA_EXPECT(!result.timed_out);
    DOBA_EXPECT_EQUAL(result.exit_code, 2);
    DOBA_EXPECT(result.output.find("Invalid test timeout") !=
                std::string::npos);
  }
}

// +===========================================================================+
// | [>] failed assertions release a blocked handler before      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("failed assertions release a blocked handler before joining") {
  const auto result = run_probe(
      {"--name", "probe failure releases a blocked handler and joins threads"});
  DOBA_EXPECT(!result.timed_out);
  DOBA_EXPECT_EQUAL(result.exit_code, 1);
  DOBA_EXPECT(result.output.find("probe blocked handler cleanup complete") !=
              std::string::npos);
  DOBA_EXPECT(result.output.find("Test timeout") == std::string::npos);
}

// +===========================================================================+
// | [>] assertion failure unwinds active transport              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("assertion failure unwinds active transport") {
  const auto result =
      run_probe({"--name", "probe failure cleans up active transport"});
  DOBA_EXPECT(!result.timed_out);
  DOBA_EXPECT_EQUAL(result.exit_code, 1);
  DOBA_EXPECT(result.output.find("probe cleanup complete") !=
              std::string::npos);
}

// +===========================================================================+
// | [>] concurrent failures remain visible                      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("runner reports every concurrent assertion failure") {
  const auto result = run_probe({"--name", "probe concurrent assertions"});
  DOBA_EXPECT(!result.timed_out);
  DOBA_EXPECT_EQUAL(result.exit_code, 1);
  std::size_t count = 0;
  std::size_t position = 0;
  while ((position = result.output.find("assertion failed: worker failure",
                                        position)) != std::string::npos) {
    ++count;
    ++position;
  }
  DOBA_EXPECT_EQUAL(count, 128);
}

// +===========================================================================+
// | [>] repeated qualified integration exclusions               ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("integration runner applies every exclusion with normalized paths") {
  const auto result = run_probe(
      {"--list", "--exclude", "probe assertion fails", "--exclude",
       "tests\\integration\\helpers\\test_helper_probe.cpp::probe blocks"});
  DOBA_EXPECT(!result.timed_out);
  DOBA_EXPECT_EQUAL(result.exit_code, 0);
  DOBA_EXPECT(result.output.find("probe passes") != std::string::npos);
  DOBA_EXPECT(result.output.find("probe assertion fails") == std::string::npos);
  DOBA_EXPECT(result.output.find(" - probe blocks") == std::string::npos);
}
