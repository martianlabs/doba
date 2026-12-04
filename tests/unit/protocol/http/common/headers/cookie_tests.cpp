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

#include "protocol/http/common/headers/cookie.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::headers::cookie;
}  // namespace

// +===========================================================================+
// | [>] check accepts valid values                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts valid values") {
  constexpr std::string_view cases[] = {
      "a=b",     "a=",       "a=abc123",     "a=!#$%&'()*+-./:<=>?@[]^_`{|}~",
      "a=\"b\"", "a=b; c=d", "a=b; c=\"d\"", "__Host-id=123",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(cookie::check(source));
    const std::string padded = "x" + std::string(source) + "y";
    DOBA_EXPECT(
        cookie::check(std::string_view(padded).substr(1, source.size())));
  }
}

// +===========================================================================+
// | [>] check rejects invalid values                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid values") {
  constexpr std::string_view cases[] = {
      "",          " ",         "=b",    "a",        "a b=c",
      "a=b;c=d",   "a=b;  c=d", "a=b; ", "a=b, c=d", "a=\"unterminated",
      "a=\"b c\"", "a=b\r",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(!cookie::check(source));
  }
}

// +===========================================================================+
// | [>] check handles string view boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check handles string view boundaries") {
  DOBA_EXPECT(!cookie::check(std::string_view{"\0", 1}));
  DOBA_EXPECT(!cookie::check(std::string_view{"a\0", 2}));
  DOBA_EXPECT(!cookie::check(std::string_view{"a\r", 2}));
  DOBA_EXPECT(!cookie::check(std::string_view{"a\n", 2}));
  DOBA_EXPECT(!cookie::check(std::string_view{"\x80", 1}));
  constexpr std::string_view seed = "a=b";
  const std::size_t positions[] = {0, seed.size() / 2, seed.size() - 1};
  for (std::size_t position : positions) {
    for (char control : {'\0', '\r', '\n', '\x7f'}) {
      std::string source(seed);
      source[position] = control;
      martianlabs::doba::tests::unit::test_helper::set_context(
          std::string(seed) + ", position " + std::to_string(position) +
          ", byte " + std::to_string(static_cast<unsigned char>(control)));
      DOBA_EXPECT(!cookie::check(source));
    }
  }
  std::string padded(seed);
  padded.push_back('\0');
  padded += "suffix";
  DOBA_EXPECT(cookie::check(std::string_view(padded.data(), seed.size())));
  DOBA_EXPECT(cookie::check("a=b"));
  DOBA_EXPECT(!cookie::check("a=" + std::string(1, static_cast<char>(0x80))));
}

// +===========================================================================+
// | [>] check accepts pair and separator boundaries             ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts pair and separator boundaries") {
  constexpr std::string_view cases[] = {
      "a=\"\"",
      "a==",
      "a=b=c",
      "a=; b=; c=\"\"",
      "first=one; second=two; third=three",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(cookie::check(source));
  }
}

// +===========================================================================+
// | [>] check rejects pair and separator boundaries             ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects pair and separator boundaries") {
  constexpr std::string_view cases[] = {
      "a=\"b\\c\"",       "a=\"b,c\"",   "a=\"b;c\"",
      "a=b;\tc=d",        "a=b; c",      "a=b; =d",
      "a=b; c=\"d\"junk", "a=\"b\"junk", "a=b\nSet-Cookie: c=d",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(!cookie::check(source));
  }
  for (const auto invalid : {"bad", "=bad", "bad=\"x\"junk", "bad=\"x y\""}) {
    for (const auto& value : {
             std::string(invalid) + "; second=two; third=three",
             "first=one; " + std::string(invalid) + "; third=three",
             "first=one; second=two; " + std::string(invalid)}) {
      martianlabs::doba::tests::unit::test_helper::set_context(value);
      DOBA_EXPECT(!cookie::check(value));
    }
  }
}

// +===========================================================================+
// | [>] check accepts only cookie-octet bytes in values         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts only cookie-octet bytes in values") {
  // RFC 6265 S4.1.1: a semicolon separates pairs; it cannot be in the value.
  for (unsigned int byte = 0; byte <= 255; ++byte) {
    if (byte == ';') {
      DOBA_EXPECT(cookie::check("a=x; y=z"));
      DOBA_EXPECT(!cookie::check("a=x;y=z"));
      DOBA_EXPECT(!cookie::check("a=\"x;y\""));
      continue;
    }
    const bool octet = byte == 0x21 || (byte >= 0x23 && byte <= 0x2b) ||
                       (byte >= 0x2d && byte <= 0x3a) ||
                       (byte >= 0x3c && byte <= 0x5b) ||
                       (byte >= 0x5d && byte <= 0x7e);
    std::string plain = "a=x";
    plain += static_cast<char>(byte);
    plain += "y";
    std::string quoted = "a=\"x";
    quoted += static_cast<char>(byte);
    quoted += "y\"";
    martianlabs::doba::tests::unit::test_helper::set_context(
        "byte " + std::to_string(byte));
    DOBA_EXPECT_EQUAL(cookie::check(plain), octet);
    DOBA_EXPECT_EQUAL(cookie::check(quoted), octet);
  }
}
