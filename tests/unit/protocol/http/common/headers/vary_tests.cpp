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

#include "protocol/http/common/headers/vary.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::headers::vary;
}  // namespace

// +===========================================================================+
// | [>] check accepts valid values                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts valid values") {
  constexpr std::string_view cases[] = {
      "",        ",",         "*", "Accept-Encoding", "accept-language",
      "A, B, C", ", A, , B,",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(vary::check(source));
    const std::string padded = "x" + std::string(source) + "y";
    DOBA_EXPECT(vary::check(std::string_view(padded).substr(1, source.size())));
  }
}

// +===========================================================================+
// | [>] check rejects invalid values                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid values") {
  constexpr std::string_view cases[] = {
      " ",   "Accept Encoding", "\"Accept\"", "Accept:", "Accept/Encoding",
      "A;B", "A,\rB",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(!vary::check(source));
  }
}

// +===========================================================================+
// | [>] check handles string view boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check handles string view boundaries") {
  DOBA_EXPECT(!vary::check(std::string_view{"\0", 1}));
  DOBA_EXPECT(!vary::check(std::string_view{"a\0", 2}));
  DOBA_EXPECT(!vary::check(std::string_view{"a\r", 2}));
  DOBA_EXPECT(!vary::check(std::string_view{"a\n", 2}));
  DOBA_EXPECT(!vary::check(std::string_view{"\x80", 1}));
  constexpr std::string_view seed = "Accept-Encoding";
  const std::size_t positions[] = {0, seed.size() / 2, seed.size() - 1};
  for (std::size_t position : positions) {
    for (char control : {'\0', '\r', '\n', '\x7f'}) {
      std::string source(seed);
      source[position] = control;
      martianlabs::doba::tests::unit::test_helper::set_context(
          std::string(seed) + ", position " + std::to_string(position) +
          ", byte " + std::to_string(static_cast<unsigned char>(control)));
      DOBA_EXPECT(!vary::check(source));
    }
  }
  std::string padded(seed);
  padded.push_back('\0');
  padded += "suffix";
  DOBA_EXPECT(vary::check(std::string_view(padded.data(), seed.size())));
}

// +===========================================================================+
// | [>] check accepts wildcard list members                     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts wildcard list members") {
  constexpr std::string_view cases[] = {
      "*, Accept",
      "Accept, *",
      "*,*",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(vary::check(source));
  }
}

// +===========================================================================+
// | [>] check rejects wildcard list members                     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects wildcard list members") {
  constexpr std::string_view cases[] = {
      "*,Accept:",
      "Accept,*;q=1",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(!vary::check(source));
    for (const auto& list : {std::string(source) + ", Accept, Accept",
                             "Accept, " + std::string(source) + ", Accept",
                             "Accept, Accept, " + std::string(source)}) {
      martianlabs::doba::tests::unit::test_helper::set_context(list);
      DOBA_EXPECT(!vary::check(list));
    }
  }
}

// +===========================================================================+
// | [>] check validates every byte inside a token               ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check validates every byte inside a token") {
  constexpr std::string_view punctuation = "!#$%&'*+-.^_`|~";
  for (unsigned int byte = 0; byte <= 255; ++byte) {
    std::string source = "a";
    source += static_cast<char>(byte);
    source += 'b';
    const bool expected =
        (byte >= '0' && byte <= '9') || (byte >= 'A' && byte <= 'Z') ||
        (byte >= 'a' && byte <= 'z') ||
        punctuation.find(static_cast<char>(byte)) != std::string_view::npos ||
        byte == ',';
    martianlabs::doba::tests::unit::test_helper::set_context(
        "byte " + std::to_string(byte));
    DOBA_EXPECT_EQUAL(vary::check(source), expected);
  }
}
