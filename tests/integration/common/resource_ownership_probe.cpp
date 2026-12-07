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
// Copyright 2026 martianLabs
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

#include <filesystem>
#include <stdexcept>
#include <utility>

#include "common/byte_storage_helpers.h"
#include "common/filesystem.h"
#include "file_directory.h"
#include "test_helper.h"

namespace {
// +===========================================================================+
// | [>] open_resources                                           ( function ) |
// +---------------------------------------------------------------------------+
std::size_t open_resources() {
#ifdef _WIN32
  DWORD count = 0;
  if (!GetProcessHandleCount(GetCurrentProcess(), &count))
    throw std::runtime_error("Cannot count native handles");
  return count;
#else
  return static_cast<std::size_t>(
      std::distance(std::filesystem::directory_iterator("/proc/self/fd"),
                    std::filesystem::directory_iterator()));
#endif
}
}  // namespace

// +===========================================================================+
// | [>] filesystem move assignment and destruction release      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "filesystem move assignment and destruction release native resources") {
  using martianlabs::doba::common::filesystem;
  martianlabs::doba::tests::file_directory directory;
  directory.write("one", "one");
  directory.write("two", "two");
  // Warm up native/runtime bookkeeping before taking the baseline.
  for (int pass = 0; pass < 2; ++pass) {
    const auto before = open_resources();
    for (int i = 0; i < (pass == 0 ? 1 : 64); ++i) {
      filesystem source, target;
      std::error_code error;
      DOBA_EXPECT(source.open(directory.path(), "one", error));
      DOBA_EXPECT(target.open(directory.path(), "two", error));
      target = std::move(source);
      if (pass != 0) DOBA_EXPECT_EQUAL(open_resources(), before + 1);
    }
    if (pass != 0) DOBA_EXPECT_EQUAL(open_resources(), before);
  }
}

// +===========================================================================+
// | [>] spill file move assignment and destruction release      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "spill file move assignment and destruction release native resources") {
  using martianlabs::doba::common::detail::byte_storage_file;
  martianlabs::doba::tests::file_directory directory;
  for (int pass = 0; pass < 2; ++pass) {
    const auto before = open_resources();
    for (int i = 0; i < (pass == 0 ? 1 : 64); ++i) {
      byte_storage_file source, target;
      std::filesystem::path source_path, target_path;
      DOBA_EXPECT(source.open(directory.path(), source_path));
      DOBA_EXPECT(target.open(directory.path(), target_path));
      target = std::move(source);
      if (pass != 0) DOBA_EXPECT_EQUAL(open_resources(), before + 1);
    }
    if (pass != 0) DOBA_EXPECT_EQUAL(open_resources(), before);
  }
}
