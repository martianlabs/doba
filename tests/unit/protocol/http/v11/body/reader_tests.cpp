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
#include <filesystem>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>

#include "body_bytes.h"
#include "common/reader.h"
#include "file_directory.h"
#include "protocol/http/v11/body/reader.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::common::filesystem;
using martianlabs::doba::protocol::http::v11::body::reader;
using martianlabs::doba::tests::unit::bytes;
}  // namespace

// +===========================================================================+
// | [>] reader is movable but not copyable                      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("reader is movable but not copyable") {
  static_assert(!std::is_copy_constructible_v<reader>);
  static_assert(!std::is_copy_assignable_v<reader>);
  static_assert(!std::is_default_constructible_v<reader>);
  static_assert(std::is_move_constructible_v<reader>);
  static_assert(std::is_move_assignable_v<reader>);
  DOBA_EXPECT(true);
}

// +===========================================================================+
// | [>] readers require an actual source                        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("readers reject empty buffers and unopened files") {
  bool empty_rejected = false;
  try {
    reader::raw(std::span<const std::byte>{}, 1);
  } catch (const std::invalid_argument&) {
    empty_rejected = true;
  }
  DOBA_EXPECT(empty_rejected);
  bool file_rejected = false;
  try {
    reader::chunked(filesystem{});
  } catch (const std::invalid_argument&) {
    file_rejected = true;
  }
  DOBA_EXPECT(file_rejected);
}

// +===========================================================================+
// | [>] chunked file source yields decoded payload              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("chunked file source yields decoded payload") {
  martianlabs::doba::tests::file_directory directory;
  directory.write("chunked", "5\r\nhello\r\n0\r\n\r\n");
  std::error_code error;
  {
    filesystem file;
    DOBA_EXPECT(file.open(directory.path(), "chunked", error));
    DOBA_EXPECT(file.is_open());
    auto value = reader::chunked(std::move(file));
    std::array<std::byte, 8> output{};
    const auto state = value.read(output);
    DOBA_EXPECT(!state.has_error);
    DOBA_EXPECT(state.produced <= output.size());
    DOBA_EXPECT(state.complete);
    DOBA_EXPECT_EQUAL(state.produced, 5);
    DOBA_EXPECT_EQUAL(
        std::string_view(reinterpret_cast<const char*>(output.data()), 5),
        "hello");
  }
}

// +===========================================================================+
// | [>] raw factory decodes only the declared body              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("raw factory decodes only the declared body") {
  auto value = reader::raw(bytes("payloadNEXT"), 7);
  std::array<std::byte, 3> output{};
  std::string decoded;
  bool complete = false;
  for (std::size_t iteration = 0; !complete && iteration <= 11; iteration++) {
    const auto state = value.read(output);
    DOBA_EXPECT(!state.has_error);
    DOBA_EXPECT(state.produced <= output.size());
    decoded.append(reinterpret_cast<const char*>(output.data()),
                   state.produced);
    complete = state.complete;
  }
  DOBA_EXPECT(complete);
  DOBA_EXPECT_EQUAL(decoded, "payload");
}

// +===========================================================================+
// | [>] chunked factory removes wire framing and trailers       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("chunked factory removes wire framing and trailers") {
  constexpr std::string_view wire =
      "5\r\nhello\r\n6;ext=yes\r\n world\r\n0\r\nX-Test: value\r\n\r\n";
  auto value = reader::chunked(bytes(wire));
  std::array<std::byte, 2> output{};
  std::string decoded;
  bool complete = false;
  for (std::size_t iteration = 0; !complete && iteration <= wire.size();
       iteration++) {
    const auto state = value.read(output);
    DOBA_EXPECT(!state.has_error);
    decoded.append(reinterpret_cast<const char*>(output.data()),
                   state.produced);
    complete = state.complete;
  }
  DOBA_EXPECT(complete);
  DOBA_EXPECT_EQUAL(decoded, "hello world");
}

// +===========================================================================+
// | [>] moves preserve partially consumed body states           ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("moves preserve partially consumed raw and chunked states") {
  for (const bool chunked : {false, true}) {
    constexpr std::string_view raw = "abc";
    constexpr std::string_view wire = "3\r\nabc\r\n0\r\n\r\n";
    auto value =
        chunked ? reader::chunked(bytes(wire)) : reader::raw(bytes(raw), 3);
    std::array<std::byte, 2> output{};
    auto first = value.read(std::span(output).first(1));
    DOBA_EXPECT(!first.has_error);
    DOBA_EXPECT_EQUAL(first.produced, 1);
    DOBA_EXPECT_EQUAL(output[0], std::byte{'a'});
    DOBA_EXPECT(!first.complete);
    reader moved(std::move(value));
    auto target = reader::raw(bytes("old"), 3);
    target = std::move(moved);
    const auto state = target.read(output);
    DOBA_EXPECT(!state.has_error);
    DOBA_EXPECT(state.complete);
    DOBA_EXPECT_EQUAL(state.produced, 2);
    DOBA_EXPECT_EQUAL(output[0], std::byte{'b'});
    DOBA_EXPECT_EQUAL(output[1], std::byte{'c'});
    DOBA_EXPECT_EQUAL(target.read(output).produced, 0);
  }
}

// +===========================================================================+
// | [>] raw and chunked factories latch native source read      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("raw and chunked factories latch native source read failures") {
  for (const bool chunked : {false, true}) {
    martianlabs::doba::tests::file_directory directory;
    directory.write("body", chunked ? "3\r\nabc\r\n0\r\n\r\n" : "abc");
    filesystem file;
    std::error_code error;
    DOBA_EXPECT(file.open(directory.path(), "body", error));
    auto value = chunked ? reader::chunked(std::move(file))
                         : reader::raw(std::move(file), 3);
    std::filesystem::resize_file(directory.path() / "body", 0);
    std::array<std::byte, 4> output;
    output.fill(std::byte{0x5a});
    for (int attempt = 0; attempt < 2; ++attempt) {
      const auto state = value.read(output);
      DOBA_EXPECT(state.has_error);
      DOBA_EXPECT_EQUAL(
          state.error,
          martianlabs::doba::protocol::http::v11::body::reader_error::io_error);
      DOBA_EXPECT(!state.complete);
      DOBA_EXPECT_EQUAL(state.produced, 0);
      for (const auto byte : output) DOBA_EXPECT_EQUAL(byte, std::byte{0x5a});
    }
  }
}
