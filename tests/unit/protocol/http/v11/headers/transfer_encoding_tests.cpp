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

#include "protocol/http/v11/headers/transfer_encoding.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::v11::connection;
using martianlabs::doba::protocol::http::v11::parsed_parameter_list;
using martianlabs::doba::protocol::http::v11::policies;
using martianlabs::doba::protocol::http::v11::verdict;
using martianlabs::doba::protocol::http::v11::headers::transfer_encoding;
}  // namespace

// +===========================================================================+
// | [>] check accepts transfer codings                          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts transfer codings") {
  constexpr std::string_view cases[] = {
      "",
      "chunked",
      "gzip",
      "compress, chunked",
      "x-coding;level=1",
      "x-coding; level = \"high\"",
  };
  for (const auto source : cases) {
    parsed_parameter_list parsed;
    DOBA_EXPECT(transfer_encoding::check(source, parsed));
    const std::string padded = "x" + std::string(source) + "y";
    parsed_parameter_list bounded;
    DOBA_EXPECT(transfer_encoding::check(
        std::string_view(padded).substr(1, source.size()), bounded));
  }
}

// +===========================================================================+
// | [>] check rejects invalid transfer codings                  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid transfer codings") {
  constexpr std::string_view cases[] = {
      " ",           "gzip;",          "gzip;=1",    "gzip;level",
      "gzip;level=", "gzip; level = ", "gzip/\"x\"",
  };
  for (const auto source : cases) {
    parsed_parameter_list parsed;
    DOBA_EXPECT(!transfer_encoding::check(source, parsed));
  }
  parsed_parameter_list parsed;
  DOBA_EXPECT(!transfer_encoding::check(std::string_view{"gzip\0", 5}, parsed));
}

// +===========================================================================+
// | [>] interpret applies transfer policies                     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("interpret applies transfer policies") {
  parsed_parameter_list parsed;
  DOBA_EXPECT(transfer_encoding::check("gzip, CHUNKED", parsed));
  martianlabs::doba::protocol::http::v11::connection state;
  policies policy;
  DOBA_EXPECT_EQUAL(transfer_encoding::interpret(parsed, state, policy),
                    verdict::kAccept);
  DOBA_EXPECT(state.chunked);
  DOBA_EXPECT_EQUAL(state.transfer_codings.size(), 2u);
  DOBA_EXPECT_EQUAL(state.transfer_codings[0], "gzip");
  DOBA_EXPECT_EQUAL(state.transfer_codings[1], "CHUNKED");
  policy.allow_chunked = false;
  martianlabs::doba::protocol::http::v11::connection denied;
  DOBA_EXPECT_EQUAL(transfer_encoding::interpret(parsed, denied, policy),
                    verdict::kReject);
  DOBA_EXPECT_EQUAL(denied.transfer_codings.size(), 2u);
  DOBA_EXPECT_EQUAL(denied.transfer_codings[0], "gzip");
  DOBA_EXPECT_EQUAL(denied.transfer_codings[1], "CHUNKED");
  DOBA_EXPECT(denied.chunked);
  policy.allow_chunked = true;
  policy.max_transfer_codings = 1;
  martianlabs::doba::protocol::http::v11::connection limited;
  DOBA_EXPECT_EQUAL(transfer_encoding::interpret(parsed, limited, policy),
                    verdict::kReject);
  DOBA_EXPECT(limited.transfer_codings.empty());
  DOBA_EXPECT(!limited.chunked);
}

// +===========================================================================+
// | [>] check accepts coding parameter boundaries               ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts coding parameter boundaries") {
  constexpr std::string_view cases[] = {
      "gzip;p=\"a,b;c\", CHUNKED",
      "gzip;p = \"\"",
      "x;p=\"a\\\"b\\\\c\"",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    parsed_parameter_list parsed;
    DOBA_EXPECT(transfer_encoding::check(source, parsed));
  }
}

// +===========================================================================+
// | [>] check rejects coding parameter boundaries               ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects coding parameter boundaries") {
  constexpr std::string_view cases[] = {
      "gzip;p=",   "gzip;p",    "gzip;p=\"x\"junk",    "gzip;p=\"x\\",
      "gzip;;p=v", "gzip;p=v;", "gzip;p=v, chunked/1",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    parsed_parameter_list parsed;
    DOBA_EXPECT(!transfer_encoding::check(source, parsed));
  }
}

// +===========================================================================+
// | [>] interpret combines repeated fields in wire order        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("interpret combines repeated fields in wire order") {
  connection state;
  policies policy;
  parsed_parameter_list first;
  DOBA_EXPECT(transfer_encoding::check("gzip;p=\"a,b\"", first));
  DOBA_EXPECT_EQUAL(transfer_encoding::interpret(first, state, policy),
                    verdict::kAccept);
  DOBA_EXPECT(!state.chunked);
  parsed_parameter_list second;
  DOBA_EXPECT(transfer_encoding::check("CHUNKED", second));
  DOBA_EXPECT_EQUAL(transfer_encoding::interpret(second, state, policy),
                    verdict::kAccept);
  DOBA_EXPECT(state.chunked);
  DOBA_EXPECT_EQUAL(state.transfer_codings.size(), 2);
  DOBA_EXPECT_EQUAL(state.transfer_codings[0], "gzip");
  DOBA_EXPECT_EQUAL(state.transfer_codings[1], "CHUNKED");
  DOBA_EXPECT(state.te_codings.empty());
}

// +===========================================================================+
// | [>] interpret limits coding count before appending          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("interpret checks the parsed coding count before appending") {
  for (std::size_t limit : {0, 1, 2, 3}) {
    parsed_parameter_list parsed;
    DOBA_EXPECT(transfer_encoding::check("gzip,chunked", parsed));
    connection state;
    policies policy;
    policy.max_transfer_codings = limit;
    const auto expected = limit == 1 ? verdict::kReject : verdict::kAccept;
    DOBA_EXPECT_EQUAL(transfer_encoding::interpret(parsed, state, policy),
                      expected);
    DOBA_EXPECT_EQUAL(state.transfer_codings.size(), limit == 1 ? 0 : 2);
  }
  policies policy;
  policy.max_transfer_codings = 2;
  connection already_over;
  already_over.transfer_codings = {"gzip", "deflate", "compress"};
  parsed_parameter_list next{{"chunked"}};
  DOBA_EXPECT_EQUAL(transfer_encoding::interpret(next, already_over, policy),
                    verdict::kReject);
  DOBA_EXPECT_EQUAL(already_over.transfer_codings.size(), 3u);
  DOBA_EXPECT_EQUAL(already_over.transfer_codings[0], "gzip");
  DOBA_EXPECT_EQUAL(already_over.transfer_codings[1], "deflate");
  DOBA_EXPECT_EQUAL(already_over.transfer_codings[2], "compress");
  DOBA_EXPECT(!already_over.chunked);
}

// +===========================================================================+
// | [>] interpret limits codings across repeated fields         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("interpret limits codings across repeated fields") {
  policies policy;
  policy.max_transfer_codings = 4;
  parsed_parameter_list first;
  parsed_parameter_list exact;
  parsed_parameter_list excess;
  DOBA_EXPECT(transfer_encoding::check("gzip, deflate", first));
  DOBA_EXPECT(transfer_encoding::check("compress, chunked", exact));
  DOBA_EXPECT(transfer_encoding::check("compress, identity, chunked", excess));

  connection accepted;
  DOBA_EXPECT_EQUAL(transfer_encoding::interpret(first, accepted, policy),
                    verdict::kAccept);
  DOBA_EXPECT_EQUAL(transfer_encoding::interpret(exact, accepted, policy),
                    verdict::kAccept);
  DOBA_EXPECT_EQUAL(accepted.transfer_codings.size(), 4);
  DOBA_EXPECT(accepted.chunked);
  connection rejected;
  DOBA_EXPECT_EQUAL(transfer_encoding::interpret(first, rejected, policy),
                    verdict::kAccept);
  DOBA_EXPECT_EQUAL(transfer_encoding::interpret(excess, rejected, policy),
                    verdict::kReject);
  DOBA_EXPECT_EQUAL(rejected.transfer_codings.size(), 2);
  DOBA_EXPECT_EQUAL(rejected.transfer_codings[0], "gzip");
  DOBA_EXPECT_EQUAL(rejected.transfer_codings[1], "deflate");
  DOBA_EXPECT(!rejected.chunked);
}
