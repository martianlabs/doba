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

#include "protocol/http/common/headers/accept_language.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::headers::accept_language;
}  // namespace

// +===========================================================================+
// | [>] check accepts valid values                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts valid values") {
  constexpr std::string_view cases[] = {
      "",
      ",",
      "*",
      "en",
      "en-US",
      "zh-Hant-CN",
      "de-CH-1996",
      "en;q=0",
      "fr-CA;q=0.750",
      "*;q=1.000",
      ", en, , fr;q=0.5,",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(accept_language::check(source));
    const std::string padded = "x" + std::string(source) + "y";
    DOBA_EXPECT(accept_language::check(
        std::string_view(padded).substr(1, source.size())));
  }
}

// +===========================================================================+
// | [>] check rejects invalid values                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid values") {
  constexpr std::string_view cases[] = {
      " ",      "-",       "en-",        "-US",
      "en--US", "123",     "abcdefghi",  "en-abcdefghi",
      "en_US",  "en;q=.5", "en;q=1.001", "\"en\"",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(!accept_language::check(source));
  }
}

// +===========================================================================+
// | [>] check handles string view boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check handles string view boundaries") {
  DOBA_EXPECT(!accept_language::check(std::string_view{"\0", 1}));
  DOBA_EXPECT(!accept_language::check(std::string_view{"a\0", 2}));
  DOBA_EXPECT(!accept_language::check(std::string_view{"a\r", 2}));
  DOBA_EXPECT(!accept_language::check(std::string_view{"a\n", 2}));
  DOBA_EXPECT(!accept_language::check(std::string_view{"\x80", 1}));
  constexpr std::string_view seed = "en-US";
  const std::size_t positions[] = {0, seed.size() / 2, seed.size() - 1};
  for (std::size_t position : positions) {
    for (char control : {'\0', '\r', '\n', '\x7f'}) {
      std::string source(seed);
      source[position] = control;
      martianlabs::doba::tests::unit::test_helper::set_context(
          std::string(seed) + ", position " + std::to_string(position) +
          ", byte " + std::to_string(static_cast<unsigned char>(control)));
      DOBA_EXPECT(!accept_language::check(source));
    }
  }
  std::string padded(seed);
  padded.push_back('\0');
  padded += "suffix";
  DOBA_EXPECT(
      accept_language::check(std::string_view(padded.data(), seed.size())));
}

// +===========================================================================+
// | [>] check accepts weight boundaries                         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts weight boundaries") {
  constexpr std::string_view cases[] = {
      "en;Q=0.000",
      "en;q=1.",
      "en\t;\tq=0.001",
      "en;q=1.00",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(accept_language::check(source));
  }
}

// +===========================================================================+
// | [>] check rejects weight boundaries                         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects weight boundaries") {
  constexpr std::string_view cases[] = {
      "en;q=0;q=1", "en;q=+0",   "en;q=00.5", "en;q=1.0000",
      "en;q=0.5x",  "en;q =0.5", "en;q= 0.5", "en;q=0.5;x=y",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(!accept_language::check(source));
    for (const auto& list : {std::string(source) + ", en, en",
                             "en, " + std::string(source) + ", en",
                             "en, en, " + std::string(source)}) {
      martianlabs::doba::tests::unit::test_helper::set_context(list);
      DOBA_EXPECT(!accept_language::check(list));
    }
  }
}

// +===========================================================================+
// | [>] check accepts subtag length boundaries                  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts subtag length boundaries") {
  constexpr std::string_view cases[] = {
      "a", "abcdefgh", "a-1", "abcdefgh-12345678", "EN-us-12345678",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(accept_language::check(source));
  }
}

// +===========================================================================+
// | [>] check rejects subtag length boundaries                  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects subtag length boundaries") {
  constexpr std::string_view cases[] = {
      "a-123456789", "abcdefgh1", "*-en", "en-*", "en-1_2",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(!accept_language::check(source));
  }
}
