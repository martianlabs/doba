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

#include "protocol/http/common/headers/sec_websocket_accept.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::headers::sec_websocket_accept;
}  // namespace

// +===========================================================================+
// | [>] check accepts valid values                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts valid values") {
  constexpr std::string_view cases[] = {
      "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=",
      "AQ==",
      "YWJjZA==",
      "YWJj",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(sec_websocket_accept::check(source));
    const std::string padded = "x" + std::string(source) + "y";
    DOBA_EXPECT(sec_websocket_accept::check(
        std::string_view(padded).substr(1, source.size())));
  }
}

// +===========================================================================+
// | [>] check rejects invalid values                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid values") {
  constexpr std::string_view cases[] = {
      "",      " ",     "A",      "A===",  "A=BC",
      "YW Jj", "YWJj*", "YWJj\n", "=YWJj", "YWJj===",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(!sec_websocket_accept::check(source));
  }
}

// +===========================================================================+
// | [>] check handles string view boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check handles string view boundaries") {
  DOBA_EXPECT(!sec_websocket_accept::check(std::string_view{"\0", 1}));
  DOBA_EXPECT(!sec_websocket_accept::check(std::string_view{"a\0", 2}));
  DOBA_EXPECT(!sec_websocket_accept::check(std::string_view{"a\r", 2}));
  DOBA_EXPECT(!sec_websocket_accept::check(std::string_view{"a\n", 2}));
  DOBA_EXPECT(!sec_websocket_accept::check(std::string_view{"\x80", 1}));
  constexpr std::string_view seed = "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=";
  const std::size_t positions[] = {0, seed.size() / 2, seed.size() - 1};
  for (std::size_t position : positions) {
    for (char control : {'\0', '\r', '\n', '\x7f'}) {
      std::string source(seed);
      source[position] = control;
      martianlabs::doba::tests::unit::test_helper::set_context(
          std::string(seed) + ", position " + std::to_string(position) +
          ", byte " + std::to_string(static_cast<unsigned char>(control)));
      DOBA_EXPECT(!sec_websocket_accept::check(source));
    }
  }
  std::string padded(seed);
  padded.push_back('\0');
  padded += "suffix";
  DOBA_EXPECT(sec_websocket_accept::check(
      std::string_view(padded.data(), seed.size())));
  for (const std::size_t length : {4u, 8u}) {
    for (std::size_t position = 0; position < length; ++position) {
      for (unsigned int byte = 0; byte <= 255; ++byte) {
        std::string value(length, 'A');
        value[position] = static_cast<char>(byte);
        const bool alphabet = (byte >= 'A' && byte <= 'Z') ||
                              (byte >= 'a' && byte <= 'z') ||
                              (byte >= '0' && byte <= '9') ||
                              byte == '+' || byte == '/';
        const bool expected = alphabet ||
                              (position == length - 1 && byte == '=');
        martianlabs::doba::tests::unit::test_helper::set_context(
            "length " + std::to_string(length) + ", position " +
            std::to_string(position) + ", byte " + std::to_string(byte));
        DOBA_EXPECT_EQUAL(sec_websocket_accept::check(value), expected);
      }
    }
  }
}

// +===========================================================================+
// | [>] check accepts base64 group boundaries                   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts base64 group boundaries") {
  constexpr std::string_view cases[] = {
      "AA==", "AAA=", "AAAA", "+/+/", "AAAAAA==", "AAAAAAA=", "AAAAAAAA",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(sec_websocket_accept::check(source));
  }
}

// +===========================================================================+
// | [>] check rejects base64 group boundaries                   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects base64 group boundaries") {
  constexpr std::string_view cases[] = {
      "=AAA",     "A=AA",     "AA=A",     "AAAA=AAA", "AAAAA===", "AA==AAAA",
      "AAA=AAAA", "AAAAAA=A", "AAAAAAA-", "AAAAAAA_", "AAAAAAA",  "AAAAAAAAA",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(!sec_websocket_accept::check(source));
  }
}
