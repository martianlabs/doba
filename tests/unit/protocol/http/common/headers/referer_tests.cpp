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

#include "protocol/http/common/headers/referer.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::headers::referer;
}  // namespace

// +===========================================================================+
// | [>] check accepts valid values                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts valid values") {
  constexpr std::string_view cases[] = {
      "",
      "/",
      "/index.html",
      "../resource",
      "?query=value",
      "https://example.com/a",
      "//example.com/path",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(referer::check(source));
    const std::string padded = "x" + std::string(source) + "y";
    DOBA_EXPECT(
        referer::check(std::string_view(padded).substr(1, source.size())));
  }
}

// +===========================================================================+
// | [>] check rejects invalid values                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid values") {
  constexpr std::string_view cases[] = {
      "#fragment",
      "/path#fragment",
      "https://example.com/#x",
      "a b",
      "%",
      "%2",
      "%GG",
      "http://[invalid",
      "a\r",
      "a\n",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(!referer::check(source));
  }
}

// +===========================================================================+
// | [>] check handles string view boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check handles string view boundaries") {
  DOBA_EXPECT(!referer::check(std::string_view{"\0", 1}));
  DOBA_EXPECT(!referer::check(std::string_view{"a\0", 2}));
  DOBA_EXPECT(!referer::check(std::string_view{"a\r", 2}));
  DOBA_EXPECT(!referer::check(std::string_view{"a\n", 2}));
  DOBA_EXPECT(!referer::check(std::string_view{"\x80", 1}));
  constexpr std::string_view seed = "/index.html";
  const std::size_t positions[] = {0, seed.size() / 2, seed.size() - 1};
  for (std::size_t position : positions) {
    for (char control : {'\0', '\r', '\n', '\x7f'}) {
      std::string source(seed);
      source[position] = control;
      martianlabs::doba::tests::unit::test_helper::set_context(
          std::string(seed) + ", position " + std::to_string(position) +
          ", byte " + std::to_string(static_cast<unsigned char>(control)));
      DOBA_EXPECT(!referer::check(source));
    }
  }
  std::string padded(seed);
  padded.push_back('\0');
  padded += "suffix";
  DOBA_EXPECT(referer::check(std::string_view(padded.data(), seed.size())));
  for (unsigned int byte = 0; byte <= 255; ++byte) {
    const bool hex_digit = (byte >= '0' && byte <= '9') ||
                           (byte >= 'A' && byte <= 'F') ||
                           (byte >= 'a' && byte <= 'f');
    for (std::size_t slot = 1; slot <= 2; ++slot) {
      std::string escaped = "%00";
      escaped[slot] = static_cast<char>(byte);
      for (const auto prefix : {"/path/", "?q="}) {
        const std::string value = std::string(prefix) + escaped;
        martianlabs::doba::tests::unit::test_helper::set_context(
            std::string(prefix) + ", slot " + std::to_string(slot) +
            ", byte " + std::to_string(byte));
        DOBA_EXPECT_EQUAL(referer::check(value), hex_digit);
      }
    }
  }
}

// +===========================================================================+
// | [>] check accepts URI component boundaries                  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts URI component boundaries") {
  constexpr std::string_view cases[] = {
      "//user:pass@[::1]:8080/a?b=c",
      "../a%2Fb?q=%23",
      "urn:example:test",
      "?q=a/b?c",
      "http://example.com:",
      "/a%00b",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(referer::check(source));
  }
}

// +===========================================================================+
// | [>] check rejects URI component boundaries                  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects URI component boundaries") {
  constexpr std::string_view cases[] = {
      "/a%",
      "/a%0",
      "/a%GG",
      "//[::1",
      "//[::1]suffix/a",
      "//host:abc/a",
      "//user@@host/a",
      "/a b",
      "/a\\b",
      "/#",
      "http://example.com/#frag",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(!referer::check(source));
  }
}
