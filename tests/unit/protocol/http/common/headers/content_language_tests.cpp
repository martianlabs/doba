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

#include "protocol/http/common/headers/content_language.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::headers::content_language;
}  // namespace

// +===========================================================================+
// | [>] check accepts valid values                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts valid values") {
  constexpr std::string_view cases[] = {
      "",           "en",
      "en-US",      "zh-Hant-CN",
      "de-CH-1996", "sl-rozaj-biske",
      "x-private",  "i-klingon",
      "en, fr-CA",  ", en, , de,",
      "en, en, en",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(content_language::check(source));
    const std::string padded = "x" + std::string(source) + "y";
    DOBA_EXPECT(content_language::check(
        std::string_view(padded).substr(1, source.size())));
  }
}

// +===========================================================================+
// | [>] check rejects invalid values                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid values") {
  constexpr std::string_view cases[] = {
      " ",      "-",      "en-",     "-US",
      "en--US", "123",    "en_US",   "en-abcdefghi",
      "en US",  "\"en\"", "en,\rfr",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(!content_language::check(source));
    // Inside a list, a whitespace-only slot is an allowed empty element.
    if (source == " ") continue;

    for (const auto& list : {std::string(source) + ", en, en",
                             "en, " + std::string(source) + ", en",
                             "en, en, " + std::string(source)}) {
      martianlabs::doba::tests::unit::test_helper::set_context(list);
      DOBA_EXPECT(!content_language::check(list));
    }
  }
}

// +===========================================================================+
// | [>] check handles string view boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check handles string view boundaries") {
  DOBA_EXPECT(!content_language::check(std::string_view{"\0", 1}));
  DOBA_EXPECT(!content_language::check(std::string_view{"a\0", 2}));
  DOBA_EXPECT(!content_language::check(std::string_view{"a\r", 2}));
  DOBA_EXPECT(!content_language::check(std::string_view{"a\n", 2}));
  DOBA_EXPECT(!content_language::check(std::string_view{"\x80", 1}));
  constexpr std::string_view seed = "en-US";
  const std::size_t positions[] = {0, seed.size() / 2, seed.size() - 1};
  for (std::size_t position : positions) {
    for (char control : {'\0', '\r', '\n', '\x7f'}) {
      std::string source(seed);
      source[position] = control;
      martianlabs::doba::tests::unit::test_helper::set_context(
          std::string(seed) + ", position " + std::to_string(position) +
          ", byte " + std::to_string(static_cast<unsigned char>(control)));
      DOBA_EXPECT(!content_language::check(source));
    }
  }
  std::string padded(seed);
  padded.push_back('\0');
  padded += "suffix";
  DOBA_EXPECT(
      content_language::check(std::string_view(padded.data(), seed.size())));
}

// +===========================================================================+
// | [>] check accepts language tag alternatives                 ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts language tag alternatives") {
  constexpr std::string_view cases[] = {
      "ab",
      "abc",
      "abcd",
      "abcde",
      "abcdefgh",
      "ab-cde-fgh-ijk",
      "ab-Latn-US",
      "ab-419",
      "ab-1234",
      "ab-abcde",
      "ab-abcdefgh",
      "ab-a-ab",
      "ab-a-abcdefgh-b-cd",
      "ab-x-a",
      "ab-X-12345678",
      "x-a",
      "X-abcdefgh",
      "zh-cmn-Hans-CN-a-extend-x-private",
      "EN-gb-OED",
      "I-AMI",
      "i-bnn",
      "i-default",
      "i-enochian",
      "i-hak",
      "i-lux",
      "i-mingo",
      "i-navajo",
      "i-pwn",
      "i-tao",
      "i-tay",
      "i-tsu",
      "sgn-BE-FR",
      "sgn-BE-NL",
      "sgn-CH-DE",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(content_language::check(source));
  }
}

// +===========================================================================+
// | [>] check rejects language tag alternatives                 ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects language tag alternatives") {
  constexpr std::string_view cases[] = {
      "a",          "abcdefghi",      "ab-cde-fgh-ijk-lmn",
      "abcd-abc",   "ab-12",          "ab-1234a!",
      "ab-a",       "ab-a-b",         "ab-a-abcdefghi",
      "ab-x",       "ab-x-abcdefghi", "ab-x-",
      "x-",         "x-abcdefghi",    "ab--US",
      "ab-US-Latn", "ab-a-ab-",       "ab-abcde!",
      "i-unknown",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(!content_language::check(source));
  }
}
