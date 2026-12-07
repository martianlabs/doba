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

#include "protocol/http/common/headers/sec_websocket_version.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::headers::sec_websocket_version;
}  // namespace

// +===========================================================================+
// | [>] check accepts valid values                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts valid values") {
  constexpr std::string_view cases[] = {
      "0", "1", "13", "255", "0, 13, 255", ", 13, , 8,",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(sec_websocket_version::check(source));
    const std::string padded = "x" + std::string(source) + "y";
    DOBA_EXPECT(sec_websocket_version::check(
        std::string_view(padded).substr(1, source.size())));
  }
}

// +===========================================================================+
// | [>] check rejects invalid values                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid values") {
  constexpr std::string_view cases[] = {
      "",    ",",   ", ,", ",\t,", " ",      "-1",  "+1",
      "256", "999", "01",  "1.0",  "\"13\"", "13;", "13,\r8",
  };
  for (const auto source : cases) {
    DOBA_EXPECT(!sec_websocket_version::check(source));
  }
}

// +===========================================================================+
// | [>] check handles string view boundaries                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check handles string view boundaries") {
  DOBA_EXPECT(!sec_websocket_version::check(std::string_view{"\0", 1}));
  DOBA_EXPECT(!sec_websocket_version::check(std::string_view{"a\0", 2}));
  DOBA_EXPECT(!sec_websocket_version::check(std::string_view{"a\r", 2}));
  DOBA_EXPECT(!sec_websocket_version::check(std::string_view{"a\n", 2}));
  DOBA_EXPECT(!sec_websocket_version::check(std::string_view{"\x80", 1}));
  constexpr std::string_view seed = "255";
  const std::size_t positions[] = {0, seed.size() / 2, seed.size() - 1};
  for (std::size_t position : positions) {
    for (char control : {'\0', '\r', '\n', '\x7f'}) {
      std::string source(seed);
      source[position] = control;
      martianlabs::doba::tests::unit::test_helper::set_context(
          std::string(seed) + ", position " + std::to_string(position) +
          ", byte " + std::to_string(static_cast<unsigned char>(control)));
      DOBA_EXPECT(!sec_websocket_version::check(source));
    }
  }
  std::string padded(seed);
  padded.push_back('\0');
  padded += "suffix";
  DOBA_EXPECT(sec_websocket_version::check(
      std::string_view(padded.data(), seed.size())));
}

// +===========================================================================+
// | [>] check accepts decimal octet boundaries                  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts decimal octet boundaries") {
  constexpr std::string_view cases[] = {
      "9", "10", "99", "100", "199", "200", "249", "250", "254",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(sec_websocket_version::check(source));
  }
  for (unsigned int value = 0; value <= 255; ++value) {
    const std::string text = std::to_string(value);
    martianlabs::doba::tests::unit::test_helper::set_context(text);
    DOBA_EXPECT(sec_websocket_version::check(text));
  }
}

// +===========================================================================+
// | [>] check rejects decimal octet boundaries                  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects decimal octet boundaries") {
  constexpr std::string_view cases[] = {
      "00",  "000", "009", "010", "099",     "1000",
      "257", "259", "260", "300", "255,256", "255x",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    DOBA_EXPECT(!sec_websocket_version::check(source));
  }
  for (unsigned int value = 256; value <= 999; ++value) {
    const std::string text = std::to_string(value);
    martianlabs::doba::tests::unit::test_helper::set_context(text);
    DOBA_EXPECT(!sec_websocket_version::check(text));
  }
  for (unsigned int value = 0; value <= 255; ++value) {
    const std::string text = "0" + std::to_string(value);
    martianlabs::doba::tests::unit::test_helper::set_context(text);
    DOBA_EXPECT(!sec_websocket_version::check(text));
  }
  for (const auto invalid : {"256", "01", "word", "13;"}) {
    for (const auto& text : {std::string(invalid) + ",13,255",
                             "0," + std::string(invalid) + ",255",
                             "0,13," + std::string(invalid)}) {
      martianlabs::doba::tests::unit::test_helper::set_context(text);
      DOBA_EXPECT(!sec_websocket_version::check(text));
    }
  }
}
