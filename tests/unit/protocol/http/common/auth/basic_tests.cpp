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

#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "protocol/http/common/auth/basic.h"
#include "protocol/http/common/auth/contracts.h"
#include "protocol/http/v11/request.h"
#include "test_helper.h"

namespace {
namespace auth = martianlabs::doba::protocol::http::auth;
using martianlabs::doba::protocol::http::target;
using martianlabs::doba::protocol::http::v11::request;

// +===========================================================================+
// | [>] credentials                                              ( function ) |
// +---------------------------------------------------------------------------+
request credentials(
    std::vector<std::pair<std::string_view, std::string_view>> headers) {
  return request::from("GET", "/", target::kOriginForm, std::move(headers), {},
                       {}, {}, {}, {}, {}, {}, false, {});
}
static_assert(auth::contracts::provider<auth::basic, request>);
}  // namespace

// +===========================================================================+
// | [>] Basic decodes credentials and splits the first colon    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("Basic decodes credentials and splits the first colon") {
  int calls = 0;
  auth::basic provider("demo",
                       [&](std::string_view user, std::string_view password) {
                         calls++;
                         return user == "alice" && password == "secret:tail";
                       });
  auto req =
      credentials({{"Authorization", "bAsIc  YWxpY2U6c2VjcmV0OnRhaWw="}});
  const auto result = provider.authenticate(req);
  DOBA_EXPECT(result.status == auth::authentication_status::kAccepted);
  DOBA_EXPECT(result.challenge.empty());
  DOBA_EXPECT_EQUAL(calls, 1);
}

// +===========================================================================+
// | [>] Basic challenges rejected credentials                   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("Basic challenges missing wrong and rejected credentials") {
  int calls = 0;
  std::string seen_user, seen_password;
  auth::basic provider("demo", [&](auto user, auto password) {
    calls++;
    seen_user = user;
    seen_password = password;
    return false;
  });
  const std::string_view inputs[] = {"", "Bearer token",
                                     "Basic YWxpY2U6c2VjcmV0"};
  for (const auto input : inputs) {
    const int before = calls;
    auto req = credentials(
        input.empty()
            ? std::vector<std::pair<std::string_view, std::string_view>>{}
            : std::vector<std::pair<std::string_view, std::string_view>>{
                  {"Authorization", input}});
    const auto result = provider.authenticate(req);
    DOBA_EXPECT(result.status == auth::authentication_status::kUnauthenticated);
    DOBA_EXPECT_EQUAL(result.challenge, "Basic realm=\"demo\"");
    const bool decoded = input == "Basic YWxpY2U6c2VjcmV0";
    DOBA_EXPECT_EQUAL(calls - before, decoded ? 1 : 0);
    if (decoded) {
      DOBA_EXPECT_EQUAL(seen_user, "alice");
      DOBA_EXPECT_EQUAL(seen_password, "secret");
    }
  }
}

// +===========================================================================+
// | [>] Basic rejects malformed credentials                     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("Basic rejects malformed credentials before calling validator") {
  int calls = 0;
  auth::basic provider("demo", [&](auto, auto) {
    calls++;
    return true;
  });
  const std::string_view inputs[] = {
      "Basic",      "Basic ",       "Basic !!!=", "Basic YQ==",
      "Basic YTo=", "Basic YTo",    "Basic YTp=", "Basic YToK",
      "Basic YTp/", "Basic YTo===", "Basic Y=To", "Basic Og== trailing"};
  for (const auto input : inputs) {
    const int before = calls;
    auto req = credentials({{"Authorization", input}});
    const auto result = provider.authenticate(req);
    if (input == "Basic YTo=") {
      DOBA_EXPECT(result.challenge.empty());
      DOBA_EXPECT_EQUAL(calls - before, 1);
      DOBA_EXPECT(result.status == auth::authentication_status::kAccepted);
    } else {
      DOBA_EXPECT_EQUAL(calls - before, 0);
      DOBA_EXPECT_EQUAL(result.challenge, "Basic realm=\"demo\"");
      DOBA_EXPECT(result.status ==
                  auth::authentication_status::kUnauthenticated);
    }
  }
  DOBA_EXPECT_EQUAL(calls, 1);
}

// +===========================================================================+
// | [>] Basic allows empty user and password                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("Basic allows empty user and password") {
  // +=========================================================================+
  // | [>] fixture                                                  ( struct ) |
  // +-------------------------------------------------------------------------+
  struct fixture {
    std::string_view encoded, user, password;
  };
  const fixture inputs[] = {
      {"Og==", "", ""}, {"OnA=", "", "p"}, {"YTo=", "a", ""}};
  for (const auto& input : inputs) {
    int calls = 0;
    std::string seen_user, seen_password;
    auth::basic provider("demo", [&](auto user, auto password) {
      calls++;
      seen_user = user;
      seen_password = password;
      return true;
    });
    const std::string header = "Basic " + std::string(input.encoded);
    auto req = credentials({{"authorization", header}});
    const auto result = provider.authenticate(req);
    DOBA_EXPECT(result.status == auth::authentication_status::kAccepted);
    DOBA_EXPECT(result.challenge.empty());
    DOBA_EXPECT_EQUAL(calls, 1);
    DOBA_EXPECT_EQUAL(seen_user, input.user);
    DOBA_EXPECT_EQUAL(seen_password, input.password);
  }
}

// +===========================================================================+
// | [>] Basic rejects duplicate Authorization fields            ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("Basic rejects duplicate Authorization fields") {
  int calls = 0;
  auth::basic provider("demo", [&](auto, auto) {
    calls++;
    return true;
  });
  auto req = credentials(
      {{"Authorization", "Basic Og=="}, {"authorization", "Basic Og=="}});
  const auto result = provider.authenticate(req);
  DOBA_EXPECT(result.status == auth::authentication_status::kInvalidRequest);
  DOBA_EXPECT(result.challenge.empty());
  DOBA_EXPECT_EQUAL(calls, 0);
  auto single = credentials({{"Authorization-Extra", "Basic other"},
                             {"aUtHoRiZaTiOn", "Basic Og=="}});
  const auto accepted = provider.authenticate(single);
  DOBA_EXPECT(accepted.status == auth::authentication_status::kAccepted);
  DOBA_EXPECT(accepted.challenge.empty());
  DOBA_EXPECT_EQUAL(calls, 1);
}

// +===========================================================================+
// | [>] Basic escapes realm and rejects control characters      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("Basic escapes realm and rejects control characters") {
  auth::basic provider("a\"b\\c", [](auto, auto) { return false; });
  auto req = credentials({});
  DOBA_EXPECT_EQUAL(provider.authenticate(req).challenge,
                    "Basic realm=\"a\\\"b\\\\c\"");
  bool rejected = false;
  try {
    auth::basic invalid("demo\r\nInjected: yes",
                        [](auto, auto) { return false; });
  } catch (const std::invalid_argument&) {
    rejected = true;
  }
  DOBA_EXPECT(rejected);
  rejected = false;
  try {
    auth::basic invalid("demo", {});
  } catch (const std::invalid_argument&) {
    rejected = true;
  }
  DOBA_EXPECT(rejected);

  for (unsigned int value = 0; value < 256; value++) {
    std::string realm(1, static_cast<char>(value));
    const bool printable = value >= 0x20 && value <= 0x7e;
    bool threw = false;
    std::string challenge;
    try {
      auth::basic candidate(realm, [](auto, auto) { return false; });
      realm[0] = 'x';  // The provider must own its configured realm.
      challenge = candidate.authenticate(req).challenge;
    } catch (const std::invalid_argument&) {
      threw = true;
    }
    DOBA_EXPECT_EQUAL(threw, !printable);
    if (printable) {
      std::string expected = "Basic realm=\"";
      if (value == 0x22 || value == 0x5c) expected += '\\';
      expected += static_cast<char>(value);
      expected += '"';
      DOBA_EXPECT_EQUAL(challenge, expected);
    }
  }
}

// +===========================================================================+
// | [>] Basic preserves credential octets                       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("Basic preserves credential octets without conversion") {
  // Fixed standard Base64 vectors for a:<byte>, in byte order 0..255.
  const std::string_view encoded[] = {
      "YToA", "YToB", "YToC", "YToD", "YToE", "YToF", "YToG", "YToH", "YToI",
      "YToJ", "YToK", "YToL", "YToM", "YToN", "YToO", "YToP", "YToQ", "YToR",
      "YToS", "YToT", "YToU", "YToV", "YToW", "YToX", "YToY", "YToZ", "YToa",
      "YTob", "YToc", "YTod", "YToe", "YTof", "YTog", "YToh", "YToi", "YToj",
      "YTok", "YTol", "YTom", "YTon", "YToo", "YTop", "YToq", "YTor", "YTos",
      "YTot", "YTou", "YTov", "YTow", "YTox", "YToy", "YToz", "YTo0", "YTo1",
      "YTo2", "YTo3", "YTo4", "YTo5", "YTo6", "YTo7", "YTo8", "YTo9", "YTo+",
      "YTo/", "YTpA", "YTpB", "YTpC", "YTpD", "YTpE", "YTpF", "YTpG", "YTpH",
      "YTpI", "YTpJ", "YTpK", "YTpL", "YTpM", "YTpN", "YTpO", "YTpP", "YTpQ",
      "YTpR", "YTpS", "YTpT", "YTpU", "YTpV", "YTpW", "YTpX", "YTpY", "YTpZ",
      "YTpa", "YTpb", "YTpc", "YTpd", "YTpe", "YTpf", "YTpg", "YTph", "YTpi",
      "YTpj", "YTpk", "YTpl", "YTpm", "YTpn", "YTpo", "YTpp", "YTpq", "YTpr",
      "YTps", "YTpt", "YTpu", "YTpv", "YTpw", "YTpx", "YTpy", "YTpz", "YTp0",
      "YTp1", "YTp2", "YTp3", "YTp4", "YTp5", "YTp6", "YTp7", "YTp8", "YTp9",
      "YTp+", "YTp/", "YTqA", "YTqB", "YTqC", "YTqD", "YTqE", "YTqF", "YTqG",
      "YTqH", "YTqI", "YTqJ", "YTqK", "YTqL", "YTqM", "YTqN", "YTqO", "YTqP",
      "YTqQ", "YTqR", "YTqS", "YTqT", "YTqU", "YTqV", "YTqW", "YTqX", "YTqY",
      "YTqZ", "YTqa", "YTqb", "YTqc", "YTqd", "YTqe", "YTqf", "YTqg", "YTqh",
      "YTqi", "YTqj", "YTqk", "YTql", "YTqm", "YTqn", "YTqo", "YTqp", "YTqq",
      "YTqr", "YTqs", "YTqt", "YTqu", "YTqv", "YTqw", "YTqx", "YTqy", "YTqz",
      "YTq0", "YTq1", "YTq2", "YTq3", "YTq4", "YTq5", "YTq6", "YTq7", "YTq8",
      "YTq9", "YTq+", "YTq/", "YTrA", "YTrB", "YTrC", "YTrD", "YTrE", "YTrF",
      "YTrG", "YTrH", "YTrI", "YTrJ", "YTrK", "YTrL", "YTrM", "YTrN", "YTrO",
      "YTrP", "YTrQ", "YTrR", "YTrS", "YTrT", "YTrU", "YTrV", "YTrW", "YTrX",
      "YTrY", "YTrZ", "YTra", "YTrb", "YTrc", "YTrd", "YTre", "YTrf", "YTrg",
      "YTrh", "YTri", "YTrj", "YTrk", "YTrl", "YTrm", "YTrn", "YTro", "YTrp",
      "YTrq", "YTrr", "YTrs", "YTrt", "YTru", "YTrv", "YTrw", "YTrx", "YTry",
      "YTrz", "YTr0", "YTr1", "YTr2", "YTr3", "YTr4", "YTr5", "YTr6", "YTr7",
      "YTr8", "YTr9", "YTr+", "YTr/",
  };
  static_assert(sizeof(encoded) / sizeof(encoded[0]) == 256);
  for (unsigned int value = 0; value < 256; value++) {
    int calls = 0;
    std::string seen_user, seen_password;
    auth::basic provider("demo", [&](auto user, auto password) {
      calls++;
      seen_user = user;
      seen_password = password;
      return true;
    });
    const std::string header = "Basic " + std::string(encoded[value]);
    auto req = credentials({{"Authorization", header}});
    const auto result = provider.authenticate(req);
    const bool allowed = value >= 0x20 && value != 0x7f;
    DOBA_EXPECT_EQUAL(calls, allowed ? 1 : 0);
    if (allowed) {
      DOBA_EXPECT(result.status == auth::authentication_status::kAccepted);
      DOBA_EXPECT(result.challenge.empty());
      DOBA_EXPECT_EQUAL(seen_user, "a");
      DOBA_EXPECT_EQUAL(seen_password,
                        std::string(1, static_cast<char>(value)));
    } else {
      DOBA_EXPECT(result.status ==
                  auth::authentication_status::kUnauthenticated);
      DOBA_EXPECT_EQUAL(result.challenge, "Basic realm=\"demo\"");
    }
  }
}
