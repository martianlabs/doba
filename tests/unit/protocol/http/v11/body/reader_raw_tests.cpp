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

#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>

#include "body_bytes.h"
#include "common/reader.h"
#include "protocol/http/v11/body/reader_raw.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::common::reader;
using martianlabs::doba::protocol::http::v11::body::reader_error;
using martianlabs::doba::protocol::http::v11::body::reader_raw;
using martianlabs::doba::tests::unit::bytes;
}  // namespace

// +===========================================================================+
// | [>] zero length completes without reading source            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("zero length completes without reading source") {
  reader source = reader::borrowed(bytes("next"));
  reader_raw value(0);
  auto state = value.read(source, {});
  DOBA_EXPECT_EQUAL(state.produced, 0);
  DOBA_EXPECT(state.complete);
  DOBA_EXPECT(!state.has_error);
  DOBA_EXPECT(!source.eof());
  std::string remaining;
  DOBA_EXPECT_EQUAL(source.read_all(remaining), 4);
  DOBA_EXPECT_EQUAL(remaining, "next");
}

// +===========================================================================+
// | [>] reads exactly content length for every output size      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("reads exactly content length for every output size") {
  constexpr std::string_view input = "payloadNEXT";
  for (std::size_t size = 1; size <= input.size(); size++) {
    reader source = reader::borrowed(bytes(input));
    reader_raw value(7);
    std::array<std::byte, 16> output{};
    std::string decoded;
    bool complete = false;
    for (std::size_t iteration = 0; !complete && iteration <= input.size();
         iteration++) {
      auto state =
          value.read(source, std::span<std::byte>(output.data(), size));
      DOBA_EXPECT(!state.has_error);
      DOBA_EXPECT(state.produced <= size);
      decoded.append(reinterpret_cast<const char*>(output.data()),
                     state.produced);
      complete = state.complete;
    }
    DOBA_EXPECT(complete);
    DOBA_EXPECT_EQUAL(decoded, "payload");
    DOBA_EXPECT(!source.eof());
    std::array<std::byte, 5> next{};
    DOBA_EXPECT_EQUAL(source.read(next), 4);
    DOBA_EXPECT_EQUAL(
        std::string_view(reinterpret_cast<const char*>(next.data()), 4),
        "NEXT");
    DOBA_EXPECT(source.eof());
  }
}

// +===========================================================================+
// | [>] empty output makes no progress                          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("empty output makes no progress") {
  reader source = reader::borrowed(bytes("a"));
  reader_raw value(1);
  const auto state = value.read(source, {});
  DOBA_EXPECT_EQUAL(state.produced, 0);
  DOBA_EXPECT(!state.complete);
  DOBA_EXPECT(!state.has_error);
  DOBA_EXPECT(!source.eof());
}

// +===========================================================================+
// | [>] truncated source reports and latches raw incomplete     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("truncated source reports and latches raw incomplete") {
  reader source = reader::borrowed(bytes("ab"));
  reader_raw value(3);
  std::array<std::byte, 3> output{};
  auto state = value.read(source, output);
  DOBA_EXPECT_EQUAL(state.produced, 2);
  DOBA_EXPECT(!state.complete);
  DOBA_EXPECT(!state.has_error);
  state = value.read(source, output);
  DOBA_EXPECT(state.has_error);
  DOBA_EXPECT_EQUAL(state.error, reader_error::raw_incomplete);
  state = value.read(source, output);
  DOBA_EXPECT(state.has_error);
  DOBA_EXPECT_EQUAL(state.error, reader_error::raw_incomplete);
  DOBA_EXPECT_EQUAL(state.produced, 0);
  DOBA_EXPECT(!value.take_view(bytes("abc"), 3));
}

// +===========================================================================+
// | [>] partial reads preserve output guards and completion     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("partial reads preserve output guards and completion") {
  auto source = reader::borrowed(bytes("abcNEXT"));
  reader_raw value(3);
  std::array<std::byte, 5> output;
  output.fill(std::byte{0x5a});
  auto state = value.read(source, std::span(output).subspan(1, 2));
  DOBA_EXPECT_EQUAL(state.produced, 2);
  DOBA_EXPECT(!state.complete);
  DOBA_EXPECT(!state.has_error);
  DOBA_EXPECT_EQUAL(output[0], std::byte{0x5a});
  DOBA_EXPECT_EQUAL(output[1], std::byte{'a'});
  DOBA_EXPECT_EQUAL(output[2], std::byte{'b'});
  DOBA_EXPECT_EQUAL(output[3], std::byte{0x5a});
  DOBA_EXPECT_EQUAL(output[4], std::byte{0x5a});
  state = value.read(source, std::span(output).subspan(1, 2));
  DOBA_EXPECT_EQUAL(state.produced, 1);
  DOBA_EXPECT(state.complete);
  DOBA_EXPECT_EQUAL(output[1], std::byte{'c'});
  DOBA_EXPECT_EQUAL(output[2], std::byte{'b'});
  state = value.read(source, output);
  DOBA_EXPECT_EQUAL(state.produced, 0);
  DOBA_EXPECT(state.complete);
  std::byte next{};
  DOBA_EXPECT(source.fetch(next));
  DOBA_EXPECT_EQUAL(next, std::byte{'N'});
}

// +===========================================================================+
// | [>] borrowed raw views respect availability limits and      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "borrowed raw views respect availability limits and partial progress") {
  constexpr std::string_view input = "payloadNEXT";
  reader_raw value(7);
  DOBA_EXPECT(!value.take_view(bytes(input), 6));
  DOBA_EXPECT(!value.take_view(bytes(input.substr(0, 6)), 7));
  reader source = reader::borrowed(bytes(input));
  std::array<std::byte, 2> output{};
  const auto first = value.read(source, output);
  DOBA_EXPECT(!first.has_error);
  DOBA_EXPECT_EQUAL(first.produced, 2);
  DOBA_EXPECT(!first.complete);
  DOBA_EXPECT(!value.take_view(bytes(input), 4));
  const auto view = value.take_view(bytes(input), 5);
  DOBA_EXPECT(view.has_value());
  DOBA_EXPECT_EQUAL(view->data(), bytes(input).data() + 2);
  DOBA_EXPECT_EQUAL(view->size(), 5);
  DOBA_EXPECT_EQUAL(
      std::string_view(reinterpret_cast<const char*>(view->data()),
                       view->size()),
      "yload");
  const auto complete = value.read(source, output);
  DOBA_EXPECT(!complete.has_error);
  DOBA_EXPECT(complete.complete);
  DOBA_EXPECT_EQUAL(complete.produced, 0);
}
