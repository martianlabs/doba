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
#include <atomic>
#include <barrier>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <thread>

#include "common/byte_storage.h"
#include "only_spill_file.h"
#include "spill_directory.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::common::byte_storage;
using martianlabs::doba::common::byte_storage_options;
using martianlabs::doba::tests::only_spill_file;
using martianlabs::doba::tests::spill_directory;

}  // namespace

// +===========================================================================+
// | [>] default spill threshold and explicit disable            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("default spill threshold and explicit disable") {
  DOBA_EXPECT_EQUAL(byte_storage_options::kDefaultSpillToDiskThreshold,
                    128 * 1024);
  spill_directory directory{"doba_byte_storage_"};
  const std::string bytes(byte_storage_options::kDefaultSpillToDiskThreshold,
                          'x');
  {
    byte_storage storage(
        byte_storage_options{.spill_dir = directory.path().string()});
    DOBA_EXPECT(storage.write(bytes.data(), bytes.size()));
    DOBA_EXPECT(only_spill_file(directory.path()).empty());
    DOBA_EXPECT(storage.write("y", 1));
    DOBA_EXPECT(!only_spill_file(directory.path()).empty());
  }
  DOBA_EXPECT(only_spill_file(directory.path()).empty());
  {
    byte_storage storage(byte_storage_options{
        .spill_to_disk_threshold = 0, .spill_dir = directory.path().string()});
    DOBA_EXPECT(storage.write(bytes.data(), bytes.size()));
    DOBA_EXPECT(storage.write("y", 1));
    DOBA_EXPECT(only_spill_file(directory.path()).empty());
  }
}

// +===========================================================================+
// | [>] spilling preserves existing files                       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("spilling preserves existing files") {
  spill_directory directory{"doba_byte_storage_"};
  const auto existing = directory.path() / "existing.tmp";
  {
    std::ofstream stream(existing, std::ios::binary);
    stream << "preserved";
  }
  {
    byte_storage storage(byte_storage_options{
        .spill_to_disk_threshold = 1, .spill_dir = directory.path().string()});
    DOBA_EXPECT(storage.write("body", 4));
    storage.finish(4);
    DOBA_EXPECT(storage.ok());
  }
  DOBA_EXPECT(only_spill_file(directory.path()).empty());
  std::ifstream stream(existing, std::ios::binary);
  std::string content((std::istreambuf_iterator<char>(stream)), {});
  DOBA_EXPECT_EQUAL(content, "preserved");
}

// +===========================================================================+
// | [>] finishing seals memory and spilled storage              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("finishing seals memory and spilled storage") {
  spill_directory directory{"doba_byte_storage_"};
  byte_storage_options cases[] = {
      {},
      {.spill_to_disk_threshold = 1, .spill_dir = directory.path().string()},
  };
  for (auto& options : cases) {
    byte_storage storage(std::move(options));
    DOBA_EXPECT(storage.write("body", 4));
    storage.finish(4);
    DOBA_EXPECT(!storage.write("x", 1));
    DOBA_EXPECT(!storage.write(nullptr, 0));
    storage.finish(1);
    DOBA_EXPECT_EQUAL(storage.total_size().value(), 4);
    std::array<char, 4> output{};
    DOBA_EXPECT_EQUAL(storage.read(output.data(), output.size()), 4);
    DOBA_EXPECT_EQUAL(std::string_view(output.data(), output.size()), "body");
  }
}

// +===========================================================================+
// | [>] memory threshold 6                                      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("storage below the threshold remains in memory") {
  spill_directory directory{"doba_byte_storage_"};
  byte_storage storage(byte_storage_options{
      .spill_to_disk_threshold = 8, .spill_dir = directory.path().string()});
  DOBA_EXPECT(storage.write("abcdef", 6));
  storage.finish(6);
  DOBA_EXPECT_EQUAL(storage.total_size().value(), 6);
  DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
  std::array<char, 6> output{};
  DOBA_EXPECT_EQUAL(storage.read(output.data(), output.size()), 6);
  DOBA_EXPECT_EQUAL(std::string_view(output.data(), output.size()), "abcdef");
  DOBA_EXPECT(storage.exhausted());
  DOBA_EXPECT(storage.ok());
}

// +===========================================================================+
// | [>] memory threshold 8                                      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("storage at the threshold remains in memory") {
  spill_directory directory{"doba_byte_storage_"};
  byte_storage storage(byte_storage_options{
      .spill_to_disk_threshold = 8, .spill_dir = directory.path().string()});
  DOBA_EXPECT(storage.write("abcdefgh", 8));
  storage.finish(8);
  DOBA_EXPECT_EQUAL(storage.total_size().value(), 8);
  DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
  std::array<char, 8> output{};
  DOBA_EXPECT_EQUAL(storage.read(output.data(), output.size()), 8);
  DOBA_EXPECT_EQUAL(std::string_view(output.data(), output.size()), "abcdefgh");
  DOBA_EXPECT(storage.exhausted());
  DOBA_EXPECT(storage.ok());
}

// +===========================================================================+
// | [>] spill preserves memory prefix                           ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("crossing the threshold preserves the memory prefix") {
  spill_directory directory{"doba_byte_storage_"};
  {
    byte_storage storage(byte_storage_options{
        .spill_to_disk_threshold = 8, .spill_dir = directory.path().string()});
    DOBA_EXPECT(storage.write("abcdef", 6));
    DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
    DOBA_EXPECT(storage.write("GHIJ", 4));
    storage.finish(10);
    DOBA_EXPECT_EQUAL(
        std::distance(std::filesystem::directory_iterator(directory.path()),
                      std::filesystem::directory_iterator()),
        1);
    std::array<char, 10> output{};
    DOBA_EXPECT_EQUAL(storage.read(output.data(), output.size()), 10);
    DOBA_EXPECT_EQUAL(std::string_view(output.data(), output.size()),
                      "abcdefGHIJ");
    DOBA_EXPECT(storage.exhausted());
    DOBA_EXPECT(storage.ok());
  }
  DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
}

// +===========================================================================+
// | [>] zero spill threshold                                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("zero threshold disables spilling") {
  spill_directory directory{"doba_byte_storage_"};
  byte_storage storage(byte_storage_options{
      .spill_to_disk_threshold = 0, .spill_dir = directory.path().string()});
  for (std::size_t i = 0; i < 4; i++) DOBA_EXPECT(storage.write("abcdefgh", 8));
  storage.finish(32);
  DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
  std::array<char, 32> output{};
  DOBA_EXPECT_EQUAL(storage.read(output.data(), output.size()), 32);
  DOBA_EXPECT_EQUAL(std::string_view(output.data(), output.size()),
                    "abcdefghabcdefghabcdefghabcdefgh");
  DOBA_EXPECT(storage.exhausted());
  DOBA_EXPECT(storage.ok());
}

// +===========================================================================+
// | [>] successive spill writes                                 ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("successive spill writes append without duplication") {
  spill_directory directory{"doba_byte_storage_"};
  {
    byte_storage storage(byte_storage_options{
        .spill_to_disk_threshold = 8, .spill_dir = directory.path().string()});
    DOBA_EXPECT(storage.write("abcdef", 6));
    DOBA_EXPECT(storage.write("GHIJ", 4));
    const auto spill = only_spill_file(directory.path());
    DOBA_EXPECT(!spill.empty());
    DOBA_EXPECT(storage.write("klmno", 5));
    storage.finish(15);
    DOBA_EXPECT_EQUAL(only_spill_file(directory.path()), spill);
    DOBA_EXPECT_EQUAL(
        std::distance(std::filesystem::directory_iterator(directory.path()),
                      std::filesystem::directory_iterator()),
        1);
    std::array<char, 15> output{};
    DOBA_EXPECT_EQUAL(storage.read(output.data(), output.size()), 15);
    DOBA_EXPECT_EQUAL(std::string_view(output.data(), output.size()),
                      "abcdefGHIJklmno");
    DOBA_EXPECT(storage.exhausted());
    DOBA_EXPECT(storage.ok());
  }
  DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
}

// +===========================================================================+
// | [>] binary storage round trip                               ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("storage preserves every byte value") {
  spill_directory directory{"doba_byte_storage_"};
  std::string input(256, '\0');
  for (std::size_t i = 0; i < input.size(); i++) {
    input[i] = static_cast<char>(i);
  }
  for (std::size_t threshold : {0, 64}) {
    {
      byte_storage storage(
          byte_storage_options{.spill_to_disk_threshold = threshold,
                               .spill_dir = directory.path().string()});
      DOBA_EXPECT(storage.write(input.data(), 63));
      DOBA_EXPECT(storage.write(input.data() + 63, input.size() - 63));
      storage.finish(input.size());
      std::string output(input.size(), '\0');
      DOBA_EXPECT_EQUAL(storage.read(output.data(), output.size()),
                        input.size());
      DOBA_EXPECT_EQUAL(output, input);
      DOBA_EXPECT(storage.exhausted());
      DOBA_EXPECT(storage.ok());
    }
    DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
  }
}

// +===========================================================================+
// | [>] memory move construction                                ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("memory move construction preserves the cursor") {
  spill_directory directory{"doba_byte_storage_"};
  {
    std::optional<byte_storage> destination;
    {
      byte_storage storage(
          byte_storage_options{.spill_to_disk_threshold = 0,
                               .spill_dir = directory.path().string()});
      DOBA_EXPECT(storage.write("abcdef", 6));
      storage.finish(6);
      std::array<char, 2> prefix{};
      DOBA_EXPECT_EQUAL(storage.read(prefix.data(), prefix.size()), 2);
      DOBA_EXPECT_EQUAL(std::string_view(prefix.data(), prefix.size()), "ab");
      destination.emplace(std::move(storage));
    }
    DOBA_EXPECT_EQUAL(std::filesystem::is_empty(directory.path()), true);
    DOBA_EXPECT_EQUAL(destination->total_size().value(), 6);
    std::array<char, 4> output{};
    DOBA_EXPECT_EQUAL((*destination).read(output.data(), output.size()), 4);
    DOBA_EXPECT_EQUAL(std::string_view(output.data(), output.size()), "cdef");
    DOBA_EXPECT((*destination).exhausted());
    DOBA_EXPECT((*destination).ok());
  }
  DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
}

// +===========================================================================+
// | [>] spill move construction                                 ( test-case ) |
// +===========================================================================+
DOBA_TEST("spill move construction transfers cursor and ownership") {
  spill_directory directory{"doba_byte_storage_"};
  {
    std::optional<byte_storage> destination;
    {
      byte_storage storage(
          byte_storage_options{.spill_to_disk_threshold = 1,
                               .spill_dir = directory.path().string()});
      DOBA_EXPECT(storage.write("abcdef", 6));
      storage.finish(6);
      std::array<char, 2> prefix{};
      DOBA_EXPECT_EQUAL(storage.read(prefix.data(), prefix.size()), 2);
      DOBA_EXPECT_EQUAL(std::string_view(prefix.data(), prefix.size()), "ab");
      destination.emplace(std::move(storage));
    }
    DOBA_EXPECT_EQUAL(std::filesystem::is_empty(directory.path()), false);
    DOBA_EXPECT_EQUAL(destination->total_size().value(), 6);
    std::array<char, 4> output{};
    DOBA_EXPECT_EQUAL((*destination).read(output.data(), output.size()), 4);
    DOBA_EXPECT_EQUAL(std::string_view(output.data(), output.size()), "cdef");
    DOBA_EXPECT((*destination).exhausted());
    DOBA_EXPECT((*destination).ok());
  }
  DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
}

// +===========================================================================+
// | [>] move assignment spill to spill                          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("spill move assignment releases the previous file") {
  spill_directory directory{"doba_byte_storage_"};
  {
    byte_storage destination(byte_storage_options{
        .spill_to_disk_threshold = 1, .spill_dir = directory.path().string()});
    DOBA_EXPECT(destination.write("old", 3));
    destination.finish(3);
    const auto previous_file = only_spill_file(directory.path());
    DOBA_EXPECT(!previous_file.empty());
    {
      byte_storage source(
          byte_storage_options{.spill_to_disk_threshold = 1,
                               .spill_dir = directory.path().string()});
      DOBA_EXPECT(source.write("abcdef", 6));
      source.finish(6);
      std::array<char, 2> prefix{};
      DOBA_EXPECT_EQUAL(source.read(prefix.data(), prefix.size()), 2);
      DOBA_EXPECT_EQUAL(std::string_view(prefix.data(), prefix.size()), "ab");
      destination = std::move(source);
      if (!previous_file.empty()) {
        DOBA_EXPECT(!std::filesystem::exists(previous_file));
      }
    }
    DOBA_EXPECT_EQUAL(
        std::distance(std::filesystem::directory_iterator(directory.path()),
                      std::filesystem::directory_iterator()),
        1);
    DOBA_EXPECT_EQUAL(destination.total_size().value(), 6);
    std::array<char, 4> output{};
    DOBA_EXPECT_EQUAL(destination.read(output.data(), output.size()), 4);
    DOBA_EXPECT_EQUAL(std::string_view(output.data(), output.size()), "cdef");
    DOBA_EXPECT(destination.exhausted());
    DOBA_EXPECT(destination.ok());
  }
  DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
}

// +===========================================================================+
// | [>] move assignment memory to spill                         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("memory move assignment releases a spilled destination") {
  spill_directory directory{"doba_byte_storage_"};
  {
    byte_storage destination(byte_storage_options{
        .spill_to_disk_threshold = 1, .spill_dir = directory.path().string()});
    DOBA_EXPECT(destination.write("old", 3));
    destination.finish(3);
    const auto previous_file = only_spill_file(directory.path());
    DOBA_EXPECT(!previous_file.empty());
    {
      byte_storage source(
          byte_storage_options{.spill_to_disk_threshold = 0,
                               .spill_dir = directory.path().string()});
      DOBA_EXPECT(source.write("abcdef", 6));
      source.finish(6);
      std::array<char, 2> prefix{};
      DOBA_EXPECT_EQUAL(source.read(prefix.data(), prefix.size()), 2);
      DOBA_EXPECT_EQUAL(std::string_view(prefix.data(), prefix.size()), "ab");
      destination = std::move(source);
      if (!previous_file.empty()) {
        DOBA_EXPECT(!std::filesystem::exists(previous_file));
      }
    }
    DOBA_EXPECT_EQUAL(
        std::distance(std::filesystem::directory_iterator(directory.path()),
                      std::filesystem::directory_iterator()),
        0);
    DOBA_EXPECT_EQUAL(destination.total_size().value(), 6);
    std::array<char, 4> output{};
    DOBA_EXPECT_EQUAL(destination.read(output.data(), output.size()), 4);
    DOBA_EXPECT_EQUAL(std::string_view(output.data(), output.size()), "cdef");
    DOBA_EXPECT(destination.exhausted());
    DOBA_EXPECT(destination.ok());
  }
  DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
}

// +===========================================================================+
// | [>] move assignment spill to memory                         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("spill move assignment replaces memory and preserves cursor") {
  spill_directory directory{"doba_byte_storage_"};
  {
    byte_storage destination(byte_storage_options{
        .spill_to_disk_threshold = 0, .spill_dir = directory.path().string()});
    DOBA_EXPECT(destination.write("old", 3));
    destination.finish(3);
    const auto previous_file = only_spill_file(directory.path());
    {
      byte_storage source(
          byte_storage_options{.spill_to_disk_threshold = 1,
                               .spill_dir = directory.path().string()});
      DOBA_EXPECT(source.write("abcdef", 6));
      source.finish(6);
      std::array<char, 2> prefix{};
      DOBA_EXPECT_EQUAL(source.read(prefix.data(), prefix.size()), 2);
      DOBA_EXPECT_EQUAL(std::string_view(prefix.data(), prefix.size()), "ab");
      destination = std::move(source);
      if (!previous_file.empty()) {
        DOBA_EXPECT(!std::filesystem::exists(previous_file));
      }
    }
    DOBA_EXPECT_EQUAL(
        std::distance(std::filesystem::directory_iterator(directory.path()),
                      std::filesystem::directory_iterator()),
        1);
    DOBA_EXPECT_EQUAL(destination.total_size().value(), 6);
    std::array<char, 4> output{};
    DOBA_EXPECT_EQUAL(destination.read(output.data(), output.size()), 4);
    DOBA_EXPECT_EQUAL(std::string_view(output.data(), output.size()), "cdef");
    DOBA_EXPECT(destination.exhausted());
    DOBA_EXPECT(destination.ok());
  }
  DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
}

// +===========================================================================+
// | [>] persistent spill creation error                         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("spill creation failure remains observable") {
  spill_directory directory{"doba_byte_storage_"};
  const auto blocked = directory.path() / "existing.tmp";
  {
    std::ofstream file(blocked);
    file << "preserved";
  }
  byte_storage storage(byte_storage_options{.spill_to_disk_threshold = 1,
                                            .spill_dir = blocked.string()});
  DOBA_EXPECT(!storage.write("abcdef", 6));
  DOBA_EXPECT(!storage.ok());
  DOBA_EXPECT(!storage.write("x", 1));
  DOBA_EXPECT(!storage.write(nullptr, 0));
  storage.finish(6);
  std::array<char, 6> output{};
  DOBA_EXPECT_EQUAL(storage.read(output.data(), output.size()), 0);
  std::byte byte{};
  DOBA_EXPECT(!storage.fetch(byte));
  DOBA_EXPECT(!storage.ok());
  DOBA_EXPECT(only_spill_file(directory.path()).empty());
  std::ifstream file(blocked);
  std::string content((std::istreambuf_iterator<char>(file)), {});
  DOBA_EXPECT_EQUAL(content, "preserved");
}

// +===========================================================================+
// | [>] shared read and fetch cursor                            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("read and fetch share one storage cursor") {
  spill_directory directory{"doba_byte_storage_"};
  for (std::size_t threshold : {0, 1}) {
    {
      byte_storage storage(
          byte_storage_options{.spill_to_disk_threshold = threshold,
                               .spill_dir = directory.path().string()});
      DOBA_EXPECT(storage.write("abcdef", 6));
      storage.finish(6);
      std::array<char, 2> prefix{};
      DOBA_EXPECT_EQUAL(storage.read(prefix.data(), prefix.size()), 2);
      DOBA_EXPECT_EQUAL(std::string_view(prefix.data(), prefix.size()), "ab");
      std::byte byte{};
      DOBA_EXPECT(storage.fetch(byte));
      DOBA_EXPECT_EQUAL(byte, std::byte{'c'});
      std::array<char, 4> tail{};
      DOBA_EXPECT_EQUAL(storage.read(tail.data(), tail.size()), 3);
      DOBA_EXPECT_EQUAL(std::string_view(tail.data(), 3), "def");
      DOBA_EXPECT(storage.exhausted());
      DOBA_EXPECT(!storage.fetch(byte));
      DOBA_EXPECT(storage.ok());
    }
    DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
  }
}

// +===========================================================================+
// | [>] concurrent spill ownership                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("concurrent spill owners keep distinct files and contents") {
  spill_directory directory{"doba_byte_storage_"};
  {
    constexpr std::size_t count = 8;
    std::array<byte_storage, count> storage;
    std::array<bool, count> written{};
    std::barrier start(static_cast<std::ptrdiff_t>(count));
    std::array<std::jthread, count> workers;
    for (std::size_t i = 0; i < count; i++) {
      workers[i] = std::jthread([&, i]() {
        start.arrive_and_wait();
        storage[i] = byte_storage(
            byte_storage_options{.spill_to_disk_threshold = 1,
                                 .spill_dir = directory.path().string()});
        const std::string value = "owner-" + std::to_string(i);
        written[i] = storage[i].write(value.data(), value.size());
        storage[i].finish(value.size());
      });
    }
    for (auto& worker : workers) worker.join();
    DOBA_EXPECT_EQUAL(
        std::distance(std::filesystem::directory_iterator(directory.path()),
                      std::filesystem::directory_iterator()),
        count);
    for (std::size_t i = 0; i < count; i++) {
      DOBA_EXPECT(written[i]);
      std::array<char, 7> output{};
      DOBA_EXPECT_EQUAL(storage[i].read(output.data(), output.size()), 7);
      DOBA_EXPECT_EQUAL(std::string_view(output.data(), output.size()),
                        "owner-" + std::to_string(i));
      DOBA_EXPECT(storage[i].ok());
    }
  }
  DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
}

// +===========================================================================+
// | [>] empty storage lifecycle                                 ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("empty storage finishes without an error") {
  byte_storage storage;
  DOBA_EXPECT(storage.write(nullptr, 0));
  storage.finish(0);
  DOBA_EXPECT_EQUAL(storage.total_size().value(), 0);
  DOBA_EXPECT(storage.exhausted());
  DOBA_EXPECT_EQUAL(storage.read(nullptr, 0), 0);
  std::byte byte{};
  DOBA_EXPECT(!storage.fetch(byte));
  DOBA_EXPECT(storage.ok());
}

// +===========================================================================+
// | [>] memory storage grows after its read cursor reaches EOF  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("memory storage can grow after its read cursor reaches EOF") {
  byte_storage value;
  DOBA_EXPECT(!value.total_size().has_value());
  DOBA_EXPECT(value.write("ab", 2));
  std::array<char, 4> output{'!', '!', '!', '!'};
  DOBA_EXPECT_EQUAL(value.read(output.data(), 1), 1);
  DOBA_EXPECT_EQUAL(output[0], 'a');
  std::byte next{};
  DOBA_EXPECT(value.fetch(next));
  DOBA_EXPECT_EQUAL(next, std::byte{'b'});
  DOBA_EXPECT(value.exhausted());
  const std::string tail(8193, 'x');
  DOBA_EXPECT(value.write(tail.data(), tail.size()));
  DOBA_EXPECT(!value.exhausted());
  value.finish(tail.size() + 2);
  std::string read_back;
  while (!value.exhausted()) {
    const std::size_t got = value.read(output.data(), 3);
    DOBA_EXPECT(got > 0);
    DOBA_EXPECT_EQUAL(output[3], '!');
    read_back.append(output.data(), got);
  }
  DOBA_EXPECT_EQUAL(read_back, tail);
  DOBA_EXPECT_EQUAL(*value.total_size(), tail.size() + 2);
  next = std::byte{'!'};
  DOBA_EXPECT(!value.fetch(next));
  DOBA_EXPECT_EQUAL(next, std::byte{'!'});
  DOBA_EXPECT(value.ok());
}

// +===========================================================================+
// | [>] explicit spilling is idempotent and preserves the       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("explicit spilling is idempotent and preserves the consumed prefix") {
  spill_directory directory{"doba_byte_storage_"};
  {
    byte_storage value(byte_storage_options{
        .spill_to_disk_threshold = 0, .spill_dir = directory.path().string()});
    DOBA_EXPECT(value.write("abcdef", 6));
    char first = '!';
    DOBA_EXPECT_EQUAL(value.read(&first, 1), 1);
    DOBA_EXPECT_EQUAL(first, 'a');
    DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
    DOBA_EXPECT(value.spill());
    const auto path = only_spill_file(directory.path());
    DOBA_EXPECT(!path.empty());
    DOBA_EXPECT(value.spill());
    DOBA_EXPECT_EQUAL(only_spill_file(directory.path()), path);
    DOBA_EXPECT(value.write("GH", 2));
    value.finish(8);
    std::array<char, 9> output;
    output.fill('!');
    DOBA_EXPECT_EQUAL(value.read(output.data(), 7), 7);
    DOBA_EXPECT_EQUAL(std::string_view(output.data(), 7), "bcdefGH");
    DOBA_EXPECT_EQUAL(output[7], '!');
    DOBA_EXPECT(value.exhausted());
    DOBA_EXPECT(value.ok());
  }
  DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
}

// +===========================================================================+
// | [>] unlinking a spill keeps its open contents and repeated  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "unlinking a spill keeps its open contents and repeated cleanup safe") {
  spill_directory directory{"doba_byte_storage_"};
  {
    byte_storage value(byte_storage_options{
        .spill_to_disk_threshold = 1, .spill_dir = directory.path().string()});
    DOBA_EXPECT(value.write("body", 4));
    value.finish(4);
    const auto path = only_spill_file(directory.path());
    DOBA_EXPECT(!path.empty());
    value.unlink_file();
    value.unlink_file();
    DOBA_EXPECT(!std::filesystem::exists(path));
    std::array<char, 4> output{};
    DOBA_EXPECT_EQUAL(value.read(output.data(), output.size()), 4);
    DOBA_EXPECT_EQUAL(std::string_view(output.data(), output.size()), "body");
    DOBA_EXPECT(value.exhausted());
    DOBA_EXPECT(value.ok());
  }
  DOBA_EXPECT(std::filesystem::is_empty(directory.path()));
}
