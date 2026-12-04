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

#include "protocol/http/common/headers/if_range.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::headers::if_range;
}  // namespace

// +===========================================================================+
// | [>] check accepts valid values                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts valid values") {
  constexpr std::string_view cases[] = {
      "\"abc\"",
      "W/\"abc\"",
      "Sun, 06 Nov 1994 08:49:37 GMT",
      "Monday, 06-Nov-94 08:49:37 GMT",
      "Mon Nov  6 08:49:37 1994",
      "Sun, 00 Nov 1994 99:99:99 GMT",
      "Sunday, 32-Nov-94 99:99:99 GMT",
      "Sun Nov 32 99:99:99 1994",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(if_range::check(source));
    const std::string padded = "x" + std::string(source) + "y";
    DOBA_EXPECT(
        if_range::check(std::string_view(padded).substr(1, source.size())));
  }
}

// +===========================================================================+
// | [>] check rejects invalid values                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid values") {
  constexpr std::string_view cases[] = {
      "",
      "*",
      "abc",
      "\"a\", \"b\"",
      "w/\"a\"",
      "Sun, 6 Nov 1994 08:49:37 GMT",
      "Sun, 06 Nov 1994 08:49:37 UTC",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(!if_range::check(source));
  }
}

// +===========================================================================+
// | [>] check handles string view boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check handles string view boundaries") {
  DOBA_EXPECT(!if_range::check(std::string_view{"\0", 1}));
  DOBA_EXPECT(!if_range::check(std::string_view{"a\0", 2}));
  DOBA_EXPECT(!if_range::check(std::string_view{"a\r", 2}));
  DOBA_EXPECT(!if_range::check(std::string_view{"a\n", 2}));
  DOBA_EXPECT(!if_range::check(std::string_view{"\x80", 1}));
  constexpr std::string_view seed = "\"abc\"";
  const std::size_t positions[] = {0, seed.size() / 2, seed.size() - 1};
  for (std::size_t position : positions) {
    for (char control : {'\0', '\r', '\n', '\x7f'}) {
      std::string source(seed);
      source[position] = control;
      martianlabs::doba::tests::unit::test_helper::set_context(
          std::string(seed) + ", position " + std::to_string(position) +
          ", byte " + std::to_string(static_cast<unsigned char>(control)));
      DOBA_EXPECT(!if_range::check(source));
    }
  }
  std::string padded(seed);
  padded.push_back('\0');
  padded += "suffix";
  DOBA_EXPECT(if_range::check(std::string_view(padded.data(), seed.size())));
  for (unsigned int byte = 0; byte <= 255; ++byte) {
    std::string source = "\"";
    source += static_cast<char>(byte);
    source += '"';
    const bool expected =
        byte == 0x21 || (byte >= 0x23 && byte <= 0x7e) || byte >= 0x80;
    martianlabs::doba::tests::unit::test_helper::set_context(
        "tag byte " + std::to_string(byte));
    DOBA_EXPECT_EQUAL(if_range::check(source), expected);
    DOBA_EXPECT_EQUAL(if_range::check("W/" + source), expected);
  }
}

// +===========================================================================+
// | [>] check accepts alternative boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts alternative boundaries") {
  constexpr std::string_view cases[] = {
      "\"\"",
      "W/\"\"",
      "\"a,b;c\"",
      "Mon Jan  1 00:00:00 2001",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(if_range::check(source));
  }
}

// +===========================================================================+
// | [>] check rejects alternative boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects alternative boundaries") {
  constexpr std::string_view cases[] = {
      "0",
      "W/ \"a\"",
      "Sun, 06 Nov 1994 08:49:37 GMTx",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(!if_range::check(source));
  }
}
