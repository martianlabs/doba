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

#include <string>
#include <string_view>

#include "protocol/http/common/headers/user_agent.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::headers::user_agent;
}  // namespace

// +===========================================================================+
// | [>] check accepts valid values                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts valid values") {
  constexpr std::string_view cases[] = {
      "doba",
      "doba/1.0",
      "doba/1.0 module/2",
      "doba (comment)",
      "doba/1.0 (nested (comment)) module",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(user_agent::check(source));
    const std::string padded = "x" + std::string(source) + "y";
    DOBA_EXPECT(
        user_agent::check(std::string_view(padded).substr(1, source.size())));
  }
}

// +===========================================================================+
// | [>] check rejects invalid values                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid values") {
  constexpr std::string_view cases[] = {
      "",          " ",         "/1.0",          "doba/",
      "doba /1.0", "doba//1.0", "doba(comment)", "doba (unterminated",
      "doba/\r",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(!user_agent::check(source));
  }
}

// +===========================================================================+
// | [>] check handles string view boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check handles string view boundaries") {
  DOBA_EXPECT(!user_agent::check(std::string_view{"\0", 1}));
  DOBA_EXPECT(!user_agent::check(std::string_view{"a\0", 2}));
  DOBA_EXPECT(!user_agent::check(std::string_view{"a\r", 2}));
  DOBA_EXPECT(!user_agent::check(std::string_view{"a\n", 2}));
  DOBA_EXPECT(!user_agent::check(std::string_view{"\x80", 1}));
  constexpr std::string_view seed = "doba/1.0";
  const std::size_t positions[] = {0, seed.size() / 2, seed.size() - 1};
  for (std::size_t position : positions) {
    for (char control : {'\0', '\r', '\n', '\x7f'}) {
      std::string source(seed);
      source[position] = control;
      martianlabs::doba::tests::unit::test_helper::set_context(
          std::string(seed) + ", position " + std::to_string(position) +
          ", byte " + std::to_string(static_cast<unsigned char>(control)));
      DOBA_EXPECT(!user_agent::check(source));
    }
  }
  std::string padded(seed);
  padded.push_back('\0');
  padded += "suffix";
  DOBA_EXPECT(user_agent::check(std::string_view(padded.data(), seed.size())));
  const std::string obs_text(1, static_cast<char>(0x80));
  DOBA_EXPECT(user_agent::check("doba/1.0 (" + obs_text + ")"));
  DOBA_EXPECT(!user_agent::check("doba" + obs_text + "/1.0"));
  for (unsigned int byte = 0; byte <= 255; ++byte) {
    const std::string middle(1, static_cast<char>(byte));
    const bool comment_byte = byte == '\t' || byte == ' ' ||
                              (byte >= 0x21 && byte <= 0x27) ||
                              (byte >= 0x2a && byte <= 0x5b) ||
                              (byte >= 0x5d && byte <= 0x7e) || byte >= 0x80;
    const bool quoted_pair =
        byte == '\t' || (byte >= 0x20 && byte <= 0x7e) || byte >= 0x80;
    martianlabs::doba::tests::unit::test_helper::set_context(
        "comment byte " + std::to_string(byte));
    DOBA_EXPECT_EQUAL(user_agent::check("Product (" + middle + ")"),
                      comment_byte);
    DOBA_EXPECT_EQUAL(
        user_agent::check("Product (" + std::string(1, '\\') + middle + ")"),
        quoted_pair);
  }
}

// +===========================================================================+
// | [>] check accepts product and comment boundaries            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts product and comment boundaries") {
  constexpr std::string_view cases[] = {
      "Product/1 (a(b)c) Other/2", "Product\t(comment)\tOther",
      "Product (a\\)b\\(c)",       "Product ()",
      "First/1 Second/2 Third/3",  "First/1 (a) Second/2 (b) Third/3",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(user_agent::check(source));
  }
}

// +===========================================================================+
// | [>] check rejects product and comment boundaries            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects product and comment boundaries") {
  constexpr std::string_view cases[] = {
      "Product/",
      "Product/1/2",
      "Product(comment)",
      "Product (unterminated",
      "Product (a\\",
      "Product (a)junk",
      "Product/1, Other/2",
      "Product ",
      "Product\t",
      "Product/1 Other/",
      "Product/1 Other//2",
      "Product/1 Other/2/3",
      "Product/1 Broken/ Last/3",
      "Product/1 (ok) Broken/ Last/3",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(!user_agent::check(source));
  }
}
