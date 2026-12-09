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

#include "protocol/http/common/headers/access_control_request_headers.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::headers::
    access_control_request_headers;
}  // namespace

// +===========================================================================+
// | [>] check accepts valid values                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts valid values") {
  constexpr std::string_view cases[] = {
      "Content-Type", "X-Custom-Header", "*", "A, B, C", ", A, , B,",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(access_control_request_headers::check(source));
    const std::string padded = "x" + std::string(source) + "y";
    DOBA_EXPECT(access_control_request_headers::check(
        std::string_view(padded).substr(1, source.size())));
  }
}

// +===========================================================================+
// | [>] check rejects invalid values                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid values") {
  constexpr std::string_view cases[] = {
      "",    ",",   ", ,",   " ", "Content Type", "\"Content-Type\"",
      "A/B", "A;B", "A,\nB",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(!access_control_request_headers::check(source));
  }
}

// +===========================================================================+
// | [>] check handles string view boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check handles string view boundaries") {
  DOBA_EXPECT(
      !access_control_request_headers::check(std::string_view{"\0", 1}));
  DOBA_EXPECT(
      !access_control_request_headers::check(std::string_view{"a\0", 2}));
  DOBA_EXPECT(
      !access_control_request_headers::check(std::string_view{"a\r", 2}));
  DOBA_EXPECT(
      !access_control_request_headers::check(std::string_view{"a\n", 2}));
  DOBA_EXPECT(
      !access_control_request_headers::check(std::string_view{"\x80", 1}));
  constexpr std::string_view seed = "Content-Type";
  const std::size_t positions[] = {0, seed.size() / 2, seed.size() - 1};
  for (std::size_t position : positions) {
    for (char control : {'\0', '\r', '\n', '\x7f'}) {
      std::string source(seed);
      source[position] = control;
      martianlabs::doba::tests::unit::test_helper::set_context(
          std::string(seed) + ", position " + std::to_string(position) +
          ", byte " + std::to_string(static_cast<unsigned char>(control)));
      DOBA_EXPECT(!access_control_request_headers::check(source));
    }
  }
  std::string padded(seed);
  padded.push_back('\0');
  padded += "suffix";
  DOBA_EXPECT(access_control_request_headers::check(
      std::string_view(padded.data(), seed.size())));
}

// +===========================================================================+
// | [>] check accepts token boundaries                          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts token boundaries") {
  constexpr std::string_view cases[] = {
      "!#$%&'*+-.^_`|~",
      "CUSTOM.EXTENSION",
      ",,X-Custom,,Other,",
      "*, X-Custom",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(access_control_request_headers::check(source));
  }
}

// +===========================================================================+
// | [>] check rejects token boundaries                          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects token boundaries") {
  constexpr std::string_view cases[] = {
      "X-Custom=1",     "X-Custom;other", "X-Custom\tOther",
      "X-Custom/Other", "A,B:",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(!access_control_request_headers::check(source));
    for (const auto& list : {std::string(source) + ", X-Valid, Y-Valid",
                             "X-Valid, " + std::string(source) + ", Y-Valid",
                             "X-Valid, Y-Valid, " + std::string(source)}) {
      martianlabs::doba::tests::unit::test_helper::set_context(list);
      DOBA_EXPECT(!access_control_request_headers::check(list));
    }
  }
}
