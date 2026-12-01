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

#include "host_port_case.h"
#include "protocol/http/v11/headers/host.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::helpers;
using martianlabs::doba::protocol::http::v11::connection;
using martianlabs::doba::protocol::http::v11::parsed_host_port;
using martianlabs::doba::protocol::http::v11::policies;
using martianlabs::doba::protocol::http::v11::verdict;
using martianlabs::doba::protocol::http::v11::headers::host;
using martianlabs::doba::tests::unit::host_port_case;
}  // namespace

// +===========================================================================+
// | [>] check parses host and optional port                     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check parses host and optional port") {
  constexpr host_port_case cases[] = {
      {"example.com", "example.com", "", helpers::host_type::kRegName},
      {"example.com:80", "example.com", "80", helpers::host_type::kRegName},
      {"192.0.2.1:8080", "192.0.2.1", "8080", helpers::host_type::kIpV4Address},
      {"[2001:db8::1]:443", "[2001:db8::1]", "443",
       helpers::host_type::kIpLiteral},
  };
  for (const auto& test : cases) {
    parsed_host_port parsed;
    DOBA_EXPECT(host::check(test.source, parsed));
    DOBA_EXPECT_EQUAL(parsed.host, test.host);
    DOBA_EXPECT_EQUAL(parsed.port, test.port);
    DOBA_EXPECT_EQUAL(parsed.type, test.type);
    const std::string padded = "x" + std::string(test.source) + "y";
    parsed_host_port bounded;
    DOBA_EXPECT(host::check(
        std::string_view(padded).substr(1, test.source.size()), bounded));
    DOBA_EXPECT_EQUAL(bounded.host, test.host);
    DOBA_EXPECT_EQUAL(bounded.port, test.port);
    DOBA_EXPECT_EQUAL(bounded.type, test.type);
  }
  parsed_host_port empty;
  DOBA_EXPECT(host::check("", empty));
  parsed_host_port empty_host;
  DOBA_EXPECT(host::check(":80", empty_host));
  parsed_host_port empty_port;
  DOBA_EXPECT(host::check("example.com:", empty_port));
  DOBA_EXPECT(empty.host.empty());
  DOBA_EXPECT(empty.port.empty());
  DOBA_EXPECT_EQUAL(empty.type, helpers::host_type::kRegName);
  DOBA_EXPECT(empty_host.host.empty());
  DOBA_EXPECT_EQUAL(empty_host.port, "80");
  DOBA_EXPECT_EQUAL(empty_host.type, helpers::host_type::kRegName);
  DOBA_EXPECT_EQUAL(empty_port.host, "example.com");
  DOBA_EXPECT(empty_port.port.empty());
  DOBA_EXPECT_EQUAL(empty_port.type, helpers::host_type::kRegName);
}

// +===========================================================================+
// | [>] check rejects invalid host values                       ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects invalid host values") {
  constexpr std::string_view cases[] = {
      " ",           "example.com:http", "example.com:65536x", "[2001:db8::1",
      "2001:db8::1", "example.com/path", "example.com ",
  };
  for (const auto source : cases) {
    parsed_host_port parsed;
    DOBA_EXPECT(!host::check(source, parsed));
  }
  parsed_host_port parsed;
  DOBA_EXPECT(!host::check(std::string_view{"host\0", 5}, parsed));
}

// +===========================================================================+
// | [>] interpret accepts parsed host                           ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("interpret accepts parsed host") {
  parsed_host_port parsed;
  DOBA_EXPECT(host::check("example.com:80", parsed));
  martianlabs::doba::protocol::http::v11::connection state;
  policies policy;
  DOBA_EXPECT_EQUAL(host::interpret(parsed, state, policy), verdict::kAccept);
}

// +===========================================================================+
// | [>] check preserves host types and exact port views         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check preserves host types and exact port views") {
  constexpr host_port_case cases[] = {
      {":", "", "", helpers::host_type::kRegName},
      {"[::1]:", "[::1]", "", helpers::host_type::kIpLiteral},
      {"[v1.a]:9", "[v1.a]", "9", helpers::host_type::kIpLiteral},
      {"host:99999", "host", "99999", helpers::host_type::kRegName},
      {"host,other", "host,other", "", helpers::host_type::kRegName},
      {"a%2Fb:000", "a%2Fb", "000", helpers::host_type::kRegName},
      {"256.0.0.1", "256.0.0.1", "", helpers::host_type::kRegName},
      {"0.0.0.0:0", "0.0.0.0", "0", helpers::host_type::kIpV4Address},
  };
  for (const auto& value : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(value.source);
    parsed_host_port parsed;
    parsed.host = "old";
    parsed.port = "123";
    DOBA_EXPECT(host::check(value.source, parsed));
    DOBA_EXPECT_EQUAL(parsed.host, value.host);
    DOBA_EXPECT_EQUAL(parsed.port, value.port);
    DOBA_EXPECT_EQUAL(parsed.type, value.type);
    DOBA_EXPECT_EQUAL(parsed.host.data(), value.source.data());
    if (!value.port.empty()) {
      DOBA_EXPECT_EQUAL(
          parsed.port.data(),
          value.source.data() + value.source.size() - value.port.size());
    }
  }
}

// +===========================================================================+
// | [>] check rejects authority delimiters                      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check rejects authority delimiters") {
  constexpr std::string_view cases[] = {
      "[::1]]", "[::1]suffix", "[::1]:+1",    "host:1:2", "user@host",
      "host?x", "host#x",      "a%",          "a%0",      "a%GG",
      "[v.a]",  "[v1.]",       "host, other",
  };
  for (const auto source : cases) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    parsed_host_port parsed;
    DOBA_EXPECT(!host::check(source, parsed));
  }
}

// +===========================================================================+
// | [>] check accepts only reg-name bytes inside a host         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("check accepts only reg-name bytes inside a host") {
  constexpr std::string_view allowed =
      "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
      "-._~!$&'()*+,;=";
  for (unsigned int byte = 0; byte <= 255; ++byte) {
    const char c = static_cast<char>(byte);
    if (c == ':') continue;
    std::string source = "a";
    source += c;
    source += "b";
    martianlabs::doba::tests::unit::test_helper::set_context(
        "byte " + std::to_string(byte));
    parsed_host_port parsed;
    DOBA_EXPECT_EQUAL(host::check(source, parsed),
                      allowed.find(c) != std::string_view::npos);
  }
  for (const std::string_view source :
       {"[fe80::1%eth0]", "[::1]\r\nX: y", "example.com:80\r\n",
        "example.com:\xEF\xBC\x98\xEF\xBC\x90", "exa\xC3\xA9mple.com"}) {
    martianlabs::doba::tests::unit::test_helper::set_context(source);
    parsed_host_port parsed;
    DOBA_EXPECT(!host::check(source, parsed));
  }
}
