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

#include "protocol/http/common/headers/content_type.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::headers::content_type;
}  // namespace

// +===========================================================================+
// | [>] check accepts valid values                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts valid values") {
  constexpr std::string_view cases[] = {
      "text/plain",
      "TEXT/PLAIN",
      "application/json",
      "application/vnd.example+json",
      "text/html;charset=utf-8",
      "text/html ; charset=utf-8",
      "text/plain;note=\"a,b;c\"",
      "text/plain;empty=\"\"",
      "text/plain;",
      "x!#$%&'*+-.^_`|~/y!#$%&'*+-.^_`|~",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(content_type::check(source));
    const std::string padded = "x" + std::string(source) + "y";
    DOBA_EXPECT(
        content_type::check(std::string_view(padded).substr(1, source.size())));
  }
}

// +===========================================================================+
// | [>] check rejects invalid values                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid values") {
  constexpr std::string_view cases[] = {
      "",
      " ",
      "text",
      "text/",
      "/plain",
      "text//plain",
      "text plain",
      "text/plain ",
      " text/plain",
      "text/plain;charset",
      "text/plain;charset=",
      "text/plain;charset =utf-8",
      "text/plain;charset=\"unterminated",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(!content_type::check(source));
  }
}

// +===========================================================================+
// | [>] check handles string view boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check handles string view boundaries") {
  DOBA_EXPECT(!content_type::check(std::string_view{"\0", 1}));
  DOBA_EXPECT(!content_type::check(std::string_view{"a\0", 2}));
  DOBA_EXPECT(!content_type::check(std::string_view{"a\r", 2}));
  DOBA_EXPECT(!content_type::check(std::string_view{"a\n", 2}));
  DOBA_EXPECT(!content_type::check(std::string_view{"\x80", 1}));
  constexpr std::string_view seed = "text/plain";
  const std::size_t positions[] = {0, seed.size() / 2, seed.size() - 1};
  for (std::size_t position : positions) {
    for (char control : {'\0', '\r', '\n', '\x7f'}) {
      std::string source(seed);
      source[position] = control;
      martianlabs::doba::tests::unit::test_helper::set_context(
          std::string(seed) + ", position " + std::to_string(position) +
          ", byte " + std::to_string(static_cast<unsigned char>(control)));
      DOBA_EXPECT(!content_type::check(source));
    }
  }
  std::string padded(seed);
  padded.push_back('\0');
  padded += "suffix";
  DOBA_EXPECT(
      content_type::check(std::string_view(padded.data(), seed.size())));
  const std::string obs_text(1, static_cast<char>(0x80));
  DOBA_EXPECT(content_type::check("text/plain;note=\"" + obs_text + "\""));
  DOBA_EXPECT(!content_type::check("text/" + obs_text + "plain"));
  for (unsigned int byte = 0; byte <= 255; ++byte) {
    std::string source = "text/plain;note=\"";
    source += static_cast<char>(byte);
    source += '"';
    const bool expected = byte == '\t' || byte == ' ' || byte == '!' ||
                          (byte >= 0x23 && byte <= 0x5b) ||
                          (byte >= 0x5d && byte <= 0x7e) || byte >= 0x80;
    martianlabs::doba::tests::unit::test_helper::set_context(
        "quoted byte " + std::to_string(byte));
    DOBA_EXPECT_EQUAL(content_type::check(source), expected);
  }
}

// +===========================================================================+
// | [>] check accepts parameter delimiters                      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts parameter delimiters") {
  constexpr std::string_view cases[] = {
      "x/y;;a=b",
      "x/y;a=\"a,b;c\";b=\"\"",
      "x/y;a=\"a\\\"b\\\\c\"",
      "x/y; ;a=b",
      "x/y;first=one;second=two;third=three",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(content_type::check(source));
  }
}

// +===========================================================================+
// | [>] check rejects parameter delimiters                      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects parameter delimiters") {
  constexpr std::string_view cases[] = {
      "x/y;a= b",    "x/y;a=b c", "x/y;a=\"a\"b",
      "x/y;a=\"a\\", "x/y;=b",    "x/y;a=b,other/type",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(!content_type::check(source));
  }
  for (const auto invalid : {"bad=", "=bad", "bad=\"x\"junk"}) {
    for (const auto& value : {
             "x/y;" + std::string(invalid) + ";second=two;third=three",
             "x/y;first=one;" + std::string(invalid) + ";third=three",
             "x/y;first=one;second=two;" + std::string(invalid)}) {
      martianlabs::doba::tests::unit::test_helper::set_context(value);
      DOBA_EXPECT(!content_type::check(value));
    }
  }
}
