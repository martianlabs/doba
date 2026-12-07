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

#include "protocol/http/common/headers/cache_control.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::headers::cache_control;
}  // namespace

// +===========================================================================+
// | [>] check accepts valid values                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts valid values") {
  constexpr std::string_view cases[] = {
      "",
      "no-cache",
      "max-age=60",
      "private=\"Set-Cookie\"",
      "foo=bar",
      "foo=\"a,b;c\"",
      "no-cache, no-store, max-age=0",
      ", no-cache, , private,",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(cache_control::check(source));
    const std::string padded = "x" + std::string(source) + "y";
    DOBA_EXPECT(cache_control::check(
        std::string_view(padded).substr(1, source.size())));
  }
}

// +===========================================================================+
// | [>] check rejects invalid values                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid values") {
  constexpr std::string_view cases[] = {
      " ",
      "=value",
      "max age=60",
      "max-age=",
      "max-age =60",
      "max-age= 60",
      "foo=\"unterminated",
      "foo=\"a\\",
      "no-cache;max-age=0",
      "no-cache,\rmax-age=0",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(!cache_control::check(source));
  }
}

// +===========================================================================+
// | [>] check handles string view boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check handles string view boundaries") {
  DOBA_EXPECT(!cache_control::check(std::string_view{"\0", 1}));
  DOBA_EXPECT(!cache_control::check(std::string_view{"a\0", 2}));
  DOBA_EXPECT(!cache_control::check(std::string_view{"a\r", 2}));
  DOBA_EXPECT(!cache_control::check(std::string_view{"a\n", 2}));
  DOBA_EXPECT(!cache_control::check(std::string_view{"\x80", 1}));
  constexpr std::string_view seed = "max-age=60";
  const std::size_t positions[] = {0, seed.size() / 2, seed.size() - 1};
  for (std::size_t position : positions) {
    for (char control : {'\0', '\r', '\n', '\x7f'}) {
      std::string source(seed);
      source[position] = control;
      martianlabs::doba::tests::unit::test_helper::set_context(
          std::string(seed) + ", position " + std::to_string(position) +
          ", byte " + std::to_string(static_cast<unsigned char>(control)));
      DOBA_EXPECT(!cache_control::check(source));
    }
  }
  std::string padded(seed);
  padded.push_back('\0');
  padded += "suffix";
  DOBA_EXPECT(
      cache_control::check(std::string_view(padded.data(), seed.size())));
  const std::string obs_text(1, static_cast<char>(0x80));
  DOBA_EXPECT(cache_control::check("note=\"" + obs_text + "\""));
  DOBA_EXPECT(!cache_control::check("max-" + obs_text + "age=60"));
  for (unsigned int byte = 0; byte <= 255; ++byte) {
    std::string source = "note=\"";
    source += static_cast<char>(byte);
    source += '"';
    const bool expected = byte == '\t' || byte == ' ' || byte == '!' ||
                          (byte >= 0x23 && byte <= 0x5b) ||
                          (byte >= 0x5d && byte <= 0x7e) || byte >= 0x80;
    martianlabs::doba::tests::unit::test_helper::set_context(
        "quoted byte " + std::to_string(byte));
    DOBA_EXPECT_EQUAL(cache_control::check(source), expected);
  }
}

// +===========================================================================+
// | [>] check accepts quoted directive boundaries               ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts quoted directive boundaries") {
  constexpr std::string_view cases[] = {
      "extension=\"\"",
      "extension=\"a,b;c\", other=value",
      "extension=\"a\\\"b\\\\c\"",
      ",,extension=v,,",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(cache_control::check(source));
  }
}

// +===========================================================================+
// | [>] check rejects quoted directive boundaries               ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects quoted directive boundaries") {
  constexpr std::string_view cases[] = {
      "extension=\"a\"b", "extension=\"a\\",     "extension =v",
      "extension= v",     "extension=v;other=x", "extension=v,other=",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(!cache_control::check(source));
    for (const auto& list : {std::string(source) + ", no-cache, no-cache",
                             "no-cache, " + std::string(source) + ", no-cache",
                             "no-cache, no-cache, " + std::string(source)}) {
      martianlabs::doba::tests::unit::test_helper::set_context(list);
      DOBA_EXPECT(!cache_control::check(list));
    }
  }
}
