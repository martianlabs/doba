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

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

#include "common/reader.h"
#include "file_directory.h"
#include "http_server.h"
#include "http_test_helper.h"
#include "protocol/http/v11/body/writer.h"
#include "tcpip_client.h"
#include "test_helper.h"

namespace {
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] socket workers                                           ( constant ) |
// +---------------------------------------------------------------------------+
// | Keep connection state separate on both platforms.                         |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
constexpr std::size_t kSocketWorkers = 2;
using martianlabs::doba::tests::file_directory;
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] general                                                 ( constants ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
constexpr std::size_t max_response_body_size_in_memory = martianlabs::doba::
    protocol::http::v11::policies::kDefaultResponseBodyMemoryThreshold;

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] general                                                    ( usings ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
using martianlabs::doba::http_server;
using martianlabs::doba::protocol::http::v11::request;
using martianlabs::doba::protocol::http::v11::response;
using martianlabs::doba::protocol::http::v11::body::body_writer;
using martianlabs::doba::tests::integration::receive_http_response;
using martianlabs::doba::tests::integration::tcpip_client;
using martianlabs::doba::tests::integration::wait_for_http_count;
}  // namespace

// +===========================================================================+
// | [>] outgoing chunk boundaries survive the transport         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("HTTP/1.1 transmits and terminates every outgoing chunk") {
  tcpip_client client;
  const uint16_t port = client.find_available_port();
  DOBA_EXPECT(port != 0);
  http_server<> http_server({.ip = "127.0.0.1", .port = std::to_string(port)});
  http_server.add_route("GET", "/chunks", [](const request&, response& res) {
    auto writer = body_writer::chunked();
    if (!writer.write("a") || !writer.write("bc") || !writer.write("def")) {
      {
        res.internal_server_error_500();
        return;
      }
    }
    res.ok_200();
    res.set_body(std::move(writer));
    return;
  });
  http_server.add_route("GET", "/next", [](const request&, response& res) {
    res.ok_200();
    res.set_body("next");
    return;
  });
  http_server.start();
  DOBA_EXPECT(client.connect(port));
  DOBA_EXPECT(client.send_all("GET /chunks HTTP/1.1\r\nHost: a\r\n\r\n"));
  const auto chunks = receive_http_response(client);
  DOBA_EXPECT(chunks.has_value());
  if (chunks.has_value()) {
    DOBA_EXPECT_EQUAL(chunks->status, "HTTP/1.1 200 OK");
    DOBA_EXPECT_EQUAL(chunks->header("Transfer-Encoding").value(), "chunked");
    DOBA_EXPECT_EQUAL(chunks->body, "abcdef");
    DOBA_EXPECT_EQUAL(chunks->wire_body,
                      "1\r\na\r\n2\r\nbc\r\n3\r\ndef\r\n0\r\n\r\n");
  }
  DOBA_EXPECT(client.send_all("GET /next HTTP/1.1\r\nHost: a\r\n\r\n"));
  const auto next = receive_http_response(client);
  DOBA_EXPECT(next.has_value());
  if (next.has_value()) {
    DOBA_EXPECT_EQUAL(next->status, "HTTP/1.1 200 OK");
    DOBA_EXPECT_EQUAL(next->body, "next");
  }
  DOBA_EXPECT(!client.has_data(std::chrono::milliseconds(100)));
  http_server.stop();
}

// +===========================================================================+
// | [>] inline and streamed response body boundary              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("HTTP/1.1 preserves binary responses across the spill boundary") {
  tcpip_client client;
  const uint16_t port = client.find_available_port();
  DOBA_EXPECT(port != 0);
  http_server<> http_server({.ip = "127.0.0.1", .port = std::to_string(port)});
  http_server.add_route(
      "GET", "/body/:size",
      [](const request&, response& res, std::size_t size) {
        std::string body(size, '\0');
        for (std::size_t index = 0; index < body.size(); index++) {
          body[index] = static_cast<char>((index * 71 + index / 17) % 256);
        }
        res.ok_200();
        res.set_body(body);
        return;
      });
  http_server.start();
  for (const std::size_t size :
       {max_response_body_size_in_memory - 1, max_response_body_size_in_memory,
        max_response_body_size_in_memory + 1}) {
    std::string expected(size, '\0');
    for (std::size_t index = 0; index < expected.size(); index++) {
      expected[index] = static_cast<char>((index * 71 + index / 17) % 256);
    }
    DOBA_EXPECT(client.connect(port));
    DOBA_EXPECT(client.send_all("GET /body/" + std::to_string(size) +
                                " HTTP/1.1\r\nHost: a\r\n\r\n"));
    const auto result = receive_http_response(client);
    DOBA_EXPECT(result.has_value());
    if (result.has_value()) {
      DOBA_EXPECT_EQUAL(result->status, "HTTP/1.1 200 OK");
      DOBA_EXPECT_EQUAL(result->body, expected);
    }
    client.close();
  }
  http_server.stop();
}

// +===========================================================================+
// | [>] cleared responses delimit persistent connections        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("HTTP/1.1 delimits cleared bodies on persistent connections") {
  tcpip_client client;
  const uint16_t port = client.find_available_port();
  DOBA_EXPECT(port != 0);
  http_server<> http_server({.ip = "127.0.0.1", .port = std::to_string(port)});
  http_server.add_route("GET", "/clear", [](const request&, response& res) {
    res.ok_200();
    res.set_body("x").clear_body().clear_body();
    return;
  });
  http_server.add_route("GET", "/next", [](const request&, response& res) {
    res.ok_200();
    res.set_body("next");
    return;
  });
  http_server.start();
  DOBA_EXPECT(client.connect(port));
  DOBA_EXPECT(client.send_all("GET /clear HTTP/1.1\r\nHost: a\r\n\r\n"));
  const auto cleared = receive_http_response(client);
  DOBA_EXPECT(cleared.has_value());
  DOBA_EXPECT_EQUAL(cleared->status, "HTTP/1.1 200 OK");
  DOBA_EXPECT_EQUAL(cleared->header("Content-Length").value(), "0");
  DOBA_EXPECT(!cleared->header("Transfer-Encoding").has_value());
  DOBA_EXPECT(cleared->body.empty());
  DOBA_EXPECT(cleared->wire_body.empty());
  DOBA_EXPECT(client.send_all("GET /next HTTP/1.1\r\nHost: a\r\n\r\n"));
  const auto next = receive_http_response(client);
  DOBA_EXPECT(next.has_value());
  DOBA_EXPECT_EQUAL(next->status, "HTTP/1.1 200 OK");
  DOBA_EXPECT_EQUAL(next->body, "next");
  DOBA_EXPECT(!client.has_data(std::chrono::milliseconds(100)));
  client.close();
  http_server.stop();
}

// +===========================================================================+
// | [>] bodyless statuses delimit sequential responses          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("HTTP/1.1 suppresses 205 and 304 bodies before successors") {
  tcpip_client client;
  const uint16_t port = client.find_available_port();
  DOBA_EXPECT(port != 0);
  http_server<> http_server({.ip = "127.0.0.1", .port = std::to_string(port)});
  http_server.add_route("GET", "/reset", [](const request&, response& res) {
    res.reset_content_205();
    res.set_body("hidden");
    return;
  });
  http_server.add_route("GET", "/cached", [](const request&, response& res) {
    res.not_modified_304();
    res.set_body("hidden");
    return;
  });
  http_server.add_route("GET", "/next", [](const request&, response& res) {
    res.ok_200();
    res.set_body("next");
    return;
  });
  http_server.start();
  DOBA_EXPECT(client.connect(port));
  DOBA_EXPECT(client.send_all("GET /reset HTTP/1.1\r\nHost: a\r\n\r\n"));
  const auto reset = receive_http_response(client);
  DOBA_EXPECT(reset.has_value());
  if (reset.has_value()) {
    DOBA_EXPECT_EQUAL(reset->status, "HTTP/1.1 205 Reset Content");
    DOBA_EXPECT_EQUAL(reset->body, "");
    DOBA_EXPECT_EQUAL(reset->header("Content-Length").value(), "0");
  }
  DOBA_EXPECT(client.send_all("GET /cached HTTP/1.1\r\nHost: a\r\n\r\n"));
  const auto cached = receive_http_response(client);
  DOBA_EXPECT(cached.has_value());
  if (cached.has_value()) {
    DOBA_EXPECT_EQUAL(cached->status, "HTTP/1.1 304 Not Modified");
    DOBA_EXPECT_EQUAL(cached->body, "");
    DOBA_EXPECT_EQUAL(cached->header("Content-Length").value(), "6");
  }
  DOBA_EXPECT(client.send_all("GET /next HTTP/1.1\r\nHost: a\r\n\r\n"));
  const auto next = receive_http_response(client);
  DOBA_EXPECT(next.has_value());
  if (next.has_value()) {
    DOBA_EXPECT_EQUAL(next->status, "HTTP/1.1 200 OK");
    DOBA_EXPECT_EQUAL(next->body, "next");
  }
  DOBA_EXPECT(!client.has_data(std::chrono::milliseconds(100)));
  http_server.stop();
}

// +===========================================================================+
// | [>] handler and serializer failures isolate their channels  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("HTTP/1.1 converts response failures and recovers on new clients") {
  tcpip_client client;
  const uint16_t port = client.find_available_port();
  DOBA_EXPECT(port != 0);
  http_server<> http_server({.ip = "127.0.0.1", .port = std::to_string(port)});
  http_server.add_route("GET", "/throw", [](const request&, response&) -> void {
    throw std::runtime_error("doba-private-sync-token");
  });
  http_server.add_route("GET", "/unknown",
                        [](const request&, response&) -> void { throw 1; });
  http_server.add_route("GET", "/framing", [](const request&, response& res) {
    res.ok_200();
    res.set_header("Transfer-Encoding", "chunked");
    res.set_header("Content-Length", "1");
    return;
  });
  http_server.add_route("GET", "/ok", [](const request&, response& res) {
    res.ok_200();
    res.set_body("ok");
    return;
  });
  http_server.start();
  // +=========================================================================+
  // | [>] failure_case                                             ( struct ) |
  // +-------------------------------------------------------------------------+
  struct failure_case {
    std::string_view path;
    std::string_view detail;
  };
  constexpr failure_case cases[] = {
      {"/throw", "doba-private-sync-token"},
      {"/unknown", "Request handler error!"},
      {"/framing", "conflicting response framing headers!"},
  };
  for (const auto& test : cases) {
    martianlabs::doba::tests::integration::test_helper::set_context(test.path);
    DOBA_EXPECT(client.connect(port));
    DOBA_EXPECT(client.send_all("GET " + std::string(test.path) +
                                " HTTP/1.1\r\nHost: a\r\n\r\n"));
    const auto result = receive_http_response(client);
    DOBA_EXPECT(result.has_value());
    if (result.has_value()) {
      DOBA_EXPECT_EQUAL(result->status, "HTTP/1.1 500 Internal Server Error");
      DOBA_EXPECT_EQUAL(result->body, "Internal Server Error");
      DOBA_EXPECT_EQUAL(result->wire_body, "Internal Server Error");
      DOBA_EXPECT_EQUAL(result->header("Content-Length").value(), "21");
      DOBA_EXPECT(result->wire_body.find(test.detail) == std::string::npos);
      for (const auto& header : result->headers) {
        DOBA_EXPECT(header.first.find(test.detail) == std::string::npos);
        DOBA_EXPECT(header.second.find(test.detail) == std::string::npos);
      }
    }
    DOBA_EXPECT(client.wait_for_close(std::chrono::seconds(3)));
    client.close();
    DOBA_EXPECT(client.connect(port));
    DOBA_EXPECT(client.send_all("GET /ok HTTP/1.1\r\nHost: a\r\n\r\n"));
    const auto recovery = receive_http_response(client);
    DOBA_EXPECT(recovery.has_value());
    DOBA_EXPECT_EQUAL(recovery->status, "HTTP/1.1 200 OK");
    DOBA_EXPECT_EQUAL(recovery->body, "ok");
    client.close();
  }

  http_server.stop();
}

// +===========================================================================+
// | [>] HEAD errors terminate after their headers               ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("HTTP/1.1 suppresses synchronous HEAD error bodies") {
  for (std::string_view scenario : {"throw", "unknown", "framing"}) {
    martianlabs::doba::tests::integration::test_helper::set_context(scenario);
    tcpip_client client;
    const uint16_t port = client.find_available_port();
    DOBA_EXPECT(port != 0);
    std::atomic<std::size_t> get_calls = 0;
    http_server<> http_server(
        {.ip = "127.0.0.1", .port = std::to_string(port)});
    http_server.add_route("HEAD", "/fail",
                          [scenario](const request&, response& res) -> void {
                            if (scenario == "throw") {
                              throw std::runtime_error("HEAD handler error!");
                            }
                            if (scenario == "unknown") throw 1;
                            res.ok_200();
                            res.set_header("Transfer-Encoding", "chunked");
                            res.set_header("Content-Length", "1");
                            return;
                          });
    http_server.add_route("GET", "/ok",
                          [&get_calls](const request&, response& res) {
                            get_calls.fetch_add(1);
                            res.ok_200();
                            res.set_body("ok");
                            return;
                          });
    http_server.start();
    DOBA_EXPECT(client.connect(port));
    DOBA_EXPECT(client.send_all("GET /ok HTTP/1.1\r\nHost: a\r\n\r\n"));
    const auto before = receive_http_response(client);
    DOBA_EXPECT(before.has_value());
    DOBA_EXPECT_EQUAL(before->status, "HTTP/1.1 200 OK");
    DOBA_EXPECT_EQUAL(before->body, "ok");
    DOBA_EXPECT(client.send_all("HEAD /fail HTTP/1.1\r\nHost: a\r\n\r\n"));
    const auto head = receive_http_response(client, true);
    DOBA_EXPECT(head.has_value());
    DOBA_EXPECT_EQUAL(head->status, "HTTP/1.1 500 Internal Server Error");
    DOBA_EXPECT_EQUAL(head->header("Content-Length").value(), "21");
    const auto trailing = client.receive_until_close(1024);
    DOBA_EXPECT(trailing.has_value());
    DOBA_EXPECT_EQUAL(*trailing, "");
    DOBA_EXPECT_EQUAL(get_calls.load(), 1);
    http_server.stop();
  }
}

namespace {
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] general                                                    ( usings ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
namespace fs = std::filesystem;
using martianlabs::doba::common::filesystem;

}  // namespace

// +===========================================================================+
// | [>] incomplete file response                                ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("HTTP closes incomplete file responses before subsequent bytes") {
  file_directory directory;
  directory.write("file", "abcdef");
  tcpip_client client;
  const auto port = client.find_available_port();
  DOBA_EXPECT(port != 0);
  std::atomic<int> file_calls{0};
  http_server<> value({.ip = "127.0.0.1", .port = std::to_string(port)});
  value.add_route("GET", "/file", [&](const request&, response& res) {
    filesystem file;
    std::error_code error;
    if (!file.open(directory.path(), "file", error)) {
      throw std::runtime_error("Unable to open file");
    }
    res.ok_200().set_header("Date", "Sun, 06 Nov 1994 08:49:37 GMT");
    const auto length = file.size();
    res.set_body(martianlabs::doba::common::reader(std::move(file)), length);
    if (file_calls.fetch_add(1) != 0)
      fs::resize_file(directory.path() / "file", 1);
    return;
  });
  value.add_route("GET", "/next", [](const request&, response& res) {
    res.ok_200();
    res.set_body("must-not-be-transmitted");
    return;
  });
  value.start();
  DOBA_EXPECT(client.connect(port));
  DOBA_EXPECT(client.send_all("GET /file HTTP/1.1\r\nHost: a\r\n\r\n"));
  const auto complete = receive_http_response(client);
  DOBA_EXPECT(complete.has_value());
  DOBA_EXPECT_EQUAL(complete->status, "HTTP/1.1 200 OK");
  DOBA_EXPECT_EQUAL(complete->body, "abcdef");
  DOBA_EXPECT_EQUAL(complete->header("Content-Length").value_or(""), "6");
  DOBA_EXPECT_EQUAL(file_calls.load(), 1);
  DOBA_EXPECT(
      client.send_all("GET /file HTTP/1.1\r\nHost: a\r\n\r\n"
                      "GET /next HTTP/1.1\r\nHost: a\r\n\r\n"));
  std::string wire;
  const auto deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds(3);
  while (wire.size() < 8192) {
    const auto remaining =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            deadline - std::chrono::steady_clock::now());
    if (remaining.count() <= 0) break;
    auto byte = client.receive(1, remaining);
    if (!byte) break;
    wire += *byte;
  }

  DOBA_EXPECT(client.error() == "eof" ||
              (client.error() == "socket" && client.connection_reset()));
  const std::string allowed_prefix =
      "HTTP/1.1 200 OK\r\nDate: Sun, 06 Nov 1994 08:49:37 GMT\r\n"
      "Content-Length: 6\r\n\r\na";
  DOBA_EXPECT(allowed_prefix.starts_with(wire));
  DOBA_EXPECT_EQUAL(file_calls.load(), 2);
  DOBA_EXPECT(wire.find("must-not-be-transmitted") == wire.npos);
  DOBA_EXPECT(wire.find("abcdef") == wire.npos);
  value.stop();
}

// +===========================================================================+
// | [>] response close drains each body representation          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("HTTP/1.1 response close drains each body representation") {
  for (const std::string_view body :
       {"inline", "reader", "spilled", "chunked"}) {
    martianlabs::doba::tests::integration::test_helper::set_context(body);
    tcpip_client client;
    const auto port = client.find_available_port();
    DOBA_EXPECT(port != 0);
    std::atomic<int> later{0};
    const std::string expected(body == "inline" ? 31 : 24001, 'c');
    auto closing = [body, expected](response& res) {
      res.ok_200();
      res.set_header("Connection", "close");
      if (body == "chunked") {
        auto writer = body_writer::chunked();
        if (!writer.write(expected)) throw std::runtime_error("Body failed");
        res.set_body(std::move(writer));
      } else if (body == "reader") {
        res.set_body(martianlabs::doba::common::reader::borrowed(std::as_bytes(
                         std::span(expected.data(), expected.size()))),
                     expected.size());
      } else {
        res.set_body(expected);
      }
      return;
    };
    http_server<> http_server({.worker_count = kSocketWorkers,
                               .ip = "127.0.0.1",
                               .port = std::to_string(port)});
    http_server.add_route("GET", "/before", [](const request&, response& res) {
      res.ok_200();
      res.set_body("before");
      return;
    });
    http_server.add_route(
        "POST", "/last",
        [closing](const request&, response& res) { closing(res); });
    http_server.add_route("GET", "/later", [&](const request&, response& res) {
      later++;
      {
        res.ok_200();
        return;
      }
    });
    http_server.start();
    DOBA_EXPECT(client.connect(port));
    DOBA_EXPECT(client.send_all("GET /before HTTP/1.1\r\nHost: a\r\n\r\n"));
    const auto before = receive_http_response(client);
    DOBA_EXPECT(before.has_value());
    if (before) {
      DOBA_EXPECT_EQUAL(before->status, "HTTP/1.1 200 OK");
      DOBA_EXPECT_EQUAL(before->body, "before");
    }
    DOBA_EXPECT(client.send_all(
        "POST /last HTTP/1.1\r\nHost: a\r\nContent-Length: 0\r\n\r\n"
        "GET /later HTTP/1.1\r\nHost: a\r\n\r\n"));
    const auto last = receive_http_response(client);
    DOBA_EXPECT(last.has_value());
    if (last) {
      DOBA_EXPECT_EQUAL(last->status, "HTTP/1.1 200 OK");
      DOBA_EXPECT_EQUAL(last->body, expected);
      DOBA_EXPECT_EQUAL(last->header("Connection").value_or(""), "close");
      if (body == "chunked") {
        DOBA_EXPECT_EQUAL(last->header("Transfer-Encoding").value_or(""),
                          "chunked");
        DOBA_EXPECT(last->wire_body.ends_with("0\r\n\r\n"));
      } else {
        DOBA_EXPECT_EQUAL(last->header("Content-Length").value_or(""),
                          std::to_string(expected.size()));
      }
    }
    const auto trailing = client.receive_until_close(1024);
    DOBA_EXPECT(trailing.has_value());
    DOBA_EXPECT(trailing->empty());
    client.close();
    http_server.stop();
    DOBA_EXPECT_EQUAL(later.load(), 0);
  }
}
