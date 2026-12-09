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

#include "protocol/http/common/headers/set_cookie.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::headers::set_cookie;
}  // namespace

// +===========================================================================+
// | [>] check accepts valid values                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts valid values") {
  constexpr std::string_view cases[] = {
      "a=b",
      "a=",
      "a=abc",
      "a=\"b\"",
      "a=b; Secure",
      "a=b; HttpOnly",
      "a=b; Path=/",
      "a=b; SameSite=Lax",
      "a=b; Expires=Sun, 06 Nov 1994 08:49:37 GMT",
      "a=b; Path=/; Secure; HttpOnly",
      "a=b; =x",
      "a=b; Path",
      "a=b; Path =/",
      "a=b; Path=",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(set_cookie::check(source));
    const std::string padded = "x" + std::string(source) + "y";
    DOBA_EXPECT(
        set_cookie::check(std::string_view(padded).substr(1, source.size())));
  }
}

// +===========================================================================+
// | [>] check rejects invalid values                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid values") {
  constexpr std::string_view cases[] = {
      "",      " ",    "=b",           "a",
      "a b=c", "a=b;", "a=b;; Secure", "a=\"unterminated",
      "a=b\r",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(!set_cookie::check(source));
  }
}

// +===========================================================================+
// | [>] check handles string view boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check handles string view boundaries") {
  DOBA_EXPECT(!set_cookie::check(std::string_view{"\0", 1}));
  DOBA_EXPECT(!set_cookie::check(std::string_view{"a\0", 2}));
  DOBA_EXPECT(!set_cookie::check(std::string_view{"a\r", 2}));
  DOBA_EXPECT(!set_cookie::check(std::string_view{"a\n", 2}));
  DOBA_EXPECT(!set_cookie::check(std::string_view{"\x80", 1}));
  constexpr std::string_view seed = "a=b";
  const std::size_t positions[] = {0, seed.size() / 2, seed.size() - 1};
  for (std::size_t position : positions) {
    for (char control : {'\0', '\r', '\n', '\x7f'}) {
      std::string source(seed);
      source[position] = control;
      martianlabs::doba::tests::unit::test_helper::set_context(
          std::string(seed) + ", position " + std::to_string(position) +
          ", byte " + std::to_string(static_cast<unsigned char>(control)));
      DOBA_EXPECT(!set_cookie::check(source));
    }
  }
  std::string padded(seed);
  padded.push_back('\0');
  padded += "suffix";
  DOBA_EXPECT(set_cookie::check(std::string_view(padded.data(), seed.size())));
  for (unsigned int byte = 0; byte <= 255; ++byte) {
    const bool cookie_octet = byte == 0x21 || (byte >= 0x23 && byte <= 0x2b) ||
                              (byte >= 0x2d && byte <= 0x3a) ||
                              (byte >= 0x3c && byte <= 0x5b) ||
                              (byte >= 0x5d && byte <= 0x7e);
    const std::string middle(1, static_cast<char>(byte));
    martianlabs::doba::tests::unit::test_helper::set_context(
        "byte " + std::to_string(byte));
    DOBA_EXPECT_EQUAL(set_cookie::check("a=x" + middle + "y"), cookie_octet);
    DOBA_EXPECT_EQUAL(set_cookie::check("a=\"x" + middle + "y\""),
                      cookie_octet);
    DOBA_EXPECT_EQUAL(set_cookie::check("a=b; Extension=x" + middle + "y"),
                      byte >= 0x20 && byte <= 0x7e && byte != ';');
  }
}

// +===========================================================================+
// | [>] check accepts attribute boundaries                      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts attribute boundaries") {
  constexpr std::string_view cases[] = {
      "a=\"\"; Secure; Secure",  "a=b; Extension=one,two",
      "a=b; Extension=\"x y\"",  "a=b; Max-Age=-1; Domain=.example.com",
      "a=b; Expires=not-a-date",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(set_cookie::check(source));
  }
}

// +===========================================================================+
// | [>] check rejects attribute boundaries                      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects attribute boundaries") {
  constexpr std::string_view cases[] = {
      "a=b; Path=/\r\nInjected: yes",
      "a=b; Path=/\n",
      "a=b; Path=/\177",
      "a=b; Secure;\tHttpOnly",
      "a=b; Path=/;Other=value",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(!set_cookie::check(source));
  }
  for (const char control : {'\0', '\r', '\n', '\x7f'}) {
    const std::string invalid = "Extension=x" + std::string(1, control) + "y";
    for (const auto& value : {"a=b; " + invalid + "; Secure; HttpOnly",
                              "a=b; Secure; " + invalid + "; HttpOnly",
                              "a=b; Secure; HttpOnly; " + invalid}) {
      martianlabs::doba::tests::unit::test_helper::set_context(
          "attribute byte " +
          std::to_string(static_cast<unsigned char>(control)));
      DOBA_EXPECT(!set_cookie::check(value));
    }
  }
}
