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
#include <chrono>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

#include "common/date_server.h"
#include "common/filesystem.h"
#include "common/reader.h"
#include "directory_link.h"
#include "file_directory.h"
#include "protocol/http/common/router.h"
#include "protocol/http/v11/decoder.h"
#include "protocol/http/v11/static_file_server.h"
#include "test_helper.h"

namespace {
using martianlabs::doba::protocol::http::router;
using martianlabs::doba::tests::file_directory;
namespace fs = std::filesystem;
using martianlabs::doba::common::date_server;
using martianlabs::doba::common::filesystem;
}  // namespace

namespace {
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] usings                                                     ( public ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
using namespace martianlabs::doba::protocol::http::v11;

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] file_request                                             ( function ) |
// +---------------------------------------------------------------------------+
// | Decode a request and check that the callback receives it.                 |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
response file_request(router<request, response>& routes,
                      std::string_view method, std::string_view path,
                      std::string_view headers = {}) {
  std::string wire = std::string(method) + " " + std::string(path) +
                     " HTTP/1.1\r\nHost: example.com\r\n" +
                     std::string(headers) + "\r\n";
  decoder<request, response> decoder;
  std::string_view decoder_input;
  std::optional<response> result;
  result.emplace();
  decoder_input = std::string_view(wire.data(), wire.size());
  auto decoded = decoder.deserialize(decoder_input);
  if (decoded.code !=
          martianlabs::doba::protocol::deserialization_status::kSucceeded ||
      !decoded.request) {
    throw std::runtime_error("Invalid test request");
  }
  const auto& value = *decoded.request;
  const auto match = routes.match(method, value.get_absolute_path());
  if (!match.handler) {
    result->not_found_404();
  } else {
    (*match.handler)(value, *result);
  }
  return std::move(*result);
}

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] file_body                                                ( function ) |
// +---------------------------------------------------------------------------+
// | Read the serialized body, including any source.                           |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
std::string file_body(response& value) {
  auto serialized = value.serialize();
  std::string body(serialized.body);
  if (serialized.source) {
    serialized.source->read_all(body);
    if (!serialized.source->eof() || serialized.source->failed())
      throw std::runtime_error("Static response source did not complete");
  }
  return body;
}

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] file_status                                              ( function ) |
// +---------------------------------------------------------------------------+
// | Return the serialized status line and headers.                            |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
std::string file_status(response& value) {
  auto serialized = value.serialize();
  return std::string(serialized.head) + std::string(serialized.body);
}

// +===========================================================================+
// | [>] captured_static_routes                                     ( struct ) |
// +---------------------------------------------------------------------------+
struct captured_static_routes {
  using callback = void (static_file_server::*)(const request&,
                                                response&) const;
  callback get = nullptr;
  // +=========================================================================+
  // | [>] add                                                      ( public ) |
  // +-------------------------------------------------------------------------+
  void add(std::string_view method, std::string_view, callback handler) {
    if (method == "GET") get = handler;
  }
};
}  // namespace

// +===========================================================================+
// | [>] static files GET and HEAD                               ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static file server serves types binary empty files and HEAD") {
  file_directory directory;
  directory.write("hello.TXT", "hello");
  directory.write("data.unknown", std::string_view("a\0b", 3));
  directory.write("empty", "");
  router<request, response> routes;
  routes.add_controller<static_file_server>("/assets/", directory.path());
  auto text = file_request(routes, "GET", "/assets/hello.TXT?version=1");
  DOBA_EXPECT_EQUAL(text.get_header("Content-Type").second, "text/plain");
  DOBA_EXPECT_EQUAL(file_body(text), "hello");
  auto binary = file_request(routes, "GET", "/assets/data.unknown");
  DOBA_EXPECT_EQUAL(binary.get_header("Content-Type").second,
                    "application/octet-stream");
  DOBA_EXPECT_EQUAL(file_body(binary), std::string("a\0b", 3));
  auto head = file_request(routes, "HEAD", "/assets/hello.TXT");
  DOBA_EXPECT_EQUAL(head.get_header("Content-Length").second, "5");
  auto serialized = head.serialize();
  DOBA_EXPECT(!serialized.source);
  DOBA_EXPECT(serialized.body.empty());
  DOBA_EXPECT(serialized.head.starts_with("HTTP/1.1 200 OK\r\n"));
  auto empty = file_request(routes, "GET", "/assets/empty");
  DOBA_EXPECT_EQUAL(file_body(empty), "");
}

// +===========================================================================+
// | [>] static files configuration and errors                   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static file server rejects invalid prefixes roots and directories") {
  file_directory directory;
  directory.write("file", "data");
  fs::create_directory(directory.path() / "sub");
  for (std::string_view prefix :
       {"", "assets", "/a/*", "/a/:id", "/a/../b", "/a//b", "/a?b"}) {
    bool threw = false;
    try {
      static_file_server value(prefix, directory.path());
    } catch (const std::invalid_argument&) {
      threw = true;
    }
    DOBA_EXPECT(threw);
  }
  bool threw = false;
  try {
    static_file_server value("/", directory.path() / "file");
  } catch (const fs::filesystem_error&) {
    threw = true;
  }
  DOBA_EXPECT(threw);
  router<request, response> routes;
  routes.add_controller<static_file_server>("/assets", directory.path());
  for (std::string_view path :
       {"/assets/missing", "/assets/sub", "/assets/sub/", "/assets/", "/assets",
        "/assets2/file"}) {
    auto result = file_request(routes, "GET", path);
    DOBA_EXPECT(file_status(result).starts_with("HTTP/1.1 404"));
  }
}

// +===========================================================================+
// | [>] static file configuration validation                    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static file policies reject escaping paths and header injection") {
  file_directory directory;
  const static_file_policies invalid[] = {
      {.index_file = "../outside"},
      {.index_file = "sub/index.html"},
      {.index_file = "/outside"},
      {.spa_fallback = "../outside"},
      {.spa_fallback = "/outside"},
      {.cache_control = "public\r\nX-Injected: yes"},
      {.cache_control = "public\nX-Injected: yes"},
      {.mime_types = {{"", "text/plain"}}},
      {.mime_types = {{"txt", "text/plain"}}},
      {.mime_types = {{".txt", ""}}},
      {.mime_types = {{".txt", "text/plain\r\nX-Injected: yes"}}},
      {.mime_types = {{".txt", "text/plain\nX-Injected: yes"}}},
  };
  for (const auto& policies : invalid) {
    bool rejected = false;
    try {
      static_file_server controller("/", directory.path(), policies);
    } catch (const std::invalid_argument&) {
      rejected = true;
    }
    DOBA_EXPECT(rejected);
  }
}

// +===========================================================================+
// | [>] static file explicit cache invalidation                 ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static invalidation removes all variants and preserves snapshots") {
  file_directory directory;
  directory.write("asset", "identity");
  directory.write("asset.br", "brotli");
  directory.write("asset.gz", "gzip");
  directory.write("unrelated", "retained");
  auto cache = std::make_shared<static_file_cache>();
  const static_file_policies policies{.cache = cache, .precompressed = true};
  static_file_server controller("/", directory.path(), policies);
  router<request, response> routes;
  routes.add_controller<static_file_server>("/", directory.path(), policies);
  auto identity = file_request(routes, "GET", "/asset");
  auto brotli =
      file_request(routes, "GET", "/asset", "Accept-Encoding: br\r\n");
  auto gzip =
      file_request(routes, "GET", "/asset", "Accept-Encoding: gzip\r\n");
  auto unrelated = file_request(routes, "GET", "/unrelated");
  const auto root_key = fs::canonical(directory.path()).generic_u8string();
  std::string key(root_key.begin(), root_key.end());
  key += '\0';
  const auto original = cache->find(key + "asset");
  const auto retained = cache->find(key + "unrelated");
  DOBA_EXPECT(cache->find(key + "asset.br") != nullptr);
  DOBA_EXPECT(cache->find(key + "asset.gz") != nullptr);
  DOBA_EXPECT(original != nullptr);
  DOBA_EXPECT(retained != nullptr);
  controller.invalidate("asset");
  for (std::string_view suffix : {"", ".br", ".gz"}) {
    DOBA_EXPECT(!cache->find(key + "asset" + std::string(suffix)));
  }
  DOBA_EXPECT(cache->find(key + "unrelated") == retained);
  auto reloaded = file_request(routes, "GET", "/asset");
  const auto replacement = cache->find(key + "asset");
  DOBA_EXPECT(replacement != nullptr);
  DOBA_EXPECT(replacement != original);
  static_file_server uncached("/", directory.path());
  uncached.invalidate("asset");
  uncached.clear_cache();
  DOBA_EXPECT(cache->find(key + "asset") == replacement);
  DOBA_EXPECT(cache->find(key + "unrelated") == retained);
  controller.clear_cache();
  DOBA_EXPECT(!cache->find(key + "asset"));
  DOBA_EXPECT(!cache->find(key + "unrelated"));
  DOBA_EXPECT_EQUAL(file_body(identity), "identity");
  DOBA_EXPECT_EQUAL(file_body(brotli), "brotli");
  DOBA_EXPECT_EQUAL(file_body(gzip), "gzip");
  DOBA_EXPECT_EQUAL(file_body(unrelated), "retained");
  DOBA_EXPECT_EQUAL(file_body(reloaded), "identity");
}

// +===========================================================================+
// | [>] static files decoded paths                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static file server uses the already decoded request path") {
  file_directory directory;
  fs::create_directory(directory.path() / "sub");
  directory.write("a b.txt", "space");
  directory.write("%2e%2e", "literal");
  directory.write("sub/file", "sub");
  router<request, response> routes;
  routes.add_controller<static_file_server>("/", directory.path());
  auto space = file_request(routes, "GET", "/a%20b.txt");
  DOBA_EXPECT_EQUAL(file_body(space), "space");
  auto literal = file_request(routes, "GET", "/%252e%252e");
  DOBA_EXPECT_EQUAL(file_body(literal), "literal");
  auto separator = file_request(routes, "GET", "/sub%2ffile");
  DOBA_EXPECT_EQUAL(file_body(separator), "sub");
  for (std::string_view path : {"/../outside", "/%2e%2e/outside", "/sub%5cfile",
                                "/C%3afile", "//file"}) {
    auto result = file_request(routes, "GET", path);
    DOBA_EXPECT(file_status(result).starts_with("HTTP/1.1 403"));
  }
}

// +===========================================================================+
// | [>] static files root escape vectors                        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static file server never escapes its root") {
  file_directory outer;
  outer.write("secret", "top-secret");
  fs::create_directory(outer.path() / "root");
  fs::create_directory(outer.path() / "root" / "sub");
  outer.write("root/sub/file", "inside");
  router<request, response> routes;
  routes.add_controller<static_file_server>("/files/", outer.path() / "root");
  std::vector<std::string> vectors{"/files/../secret",
                                   "/files/sub/../../secret",
                                   "/files/sub/%2e%2e/%2e%2e/secret",
                                   "/files/%2E%2E/secret",
                                   "/files/sub%2f..%2f..%2fsecret",
                                   "/files/.%2fsub/file",
                                   "/files/sub/./file",
                                   "/files/sub//file",
                                   "/files/..%5csecret",
                                   "/files/sub%5c..%5c..%5csecret",
                                   "/files/%01secret",
                                   "/files/sub%7ffile",
                                   "/files/C%3a%5csecret",
                                   "/files/file%3a%3a$DATA"};
  const auto absolute = (outer.path() / "secret").generic_string();
  std::string encoded;
  for (const char c : absolute) {
    if (c == ':') {
      encoded += "%3a";
    } else {
      encoded += c;
    }
  }
  vectors.push_back("/files/" + encoded);
  for (const auto& path : vectors) {
    martianlabs::doba::tests::unit::test_helper::set_context(path);
    const std::string wire =
        "GET " + path + " HTTP/1.1\r\nHost: example.com\r\n\r\n";
    decoder<request, response> value;
    std::string_view value_input;
    value_input = std::string_view(wire.data(), wire.size());
    auto decoded = value.deserialize(value_input);
    if (!decoded.request) {
      DOBA_EXPECT_EQUAL(
          decoded.code,
          martianlabs::doba::protocol::deserialization_status::kInvalidSource);
      continue;
    }
    auto result = file_request(routes, "GET", path);
    auto serialized = result.serialize();
    const std::string status(std::string(serialized.head) +
                             std::string(serialized.body));
    DOBA_EXPECT(status.starts_with("HTTP/1.1 403") ||
                status.starts_with("HTTP/1.1 404"));
    DOBA_EXPECT(!serialized.source);
    DOBA_EXPECT(status.find("top-secret") == std::string_view::npos);
  }
  auto control = file_request(routes, "GET", "/files/sub/file");
  DOBA_EXPECT_EQUAL(file_body(control), "inside");
}

// +===========================================================================+
// | [>] static files direct access                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static file server opens a fresh source without preloading") {
  file_directory directory;
  directory.write("file", "old");
  router<request, response> routes;
  routes.add_controller<static_file_server>("/", directory.path());
  auto first = file_request(routes, "GET", "/file");
  directory.write("file", "new");
  DOBA_EXPECT_EQUAL(file_body(first), "new");
  directory.write("file", "longer");
  auto second = file_request(routes, "GET", "/file");
  DOBA_EXPECT_EQUAL(file_body(second), "longer");
}

// +===========================================================================+
// | [>] static files preconditions                              ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static file server evaluates representation conditions") {
  file_directory directory;
  directory.write("file", "data");
  router<request, response> routes;
  routes.add_controller<static_file_server>("/", directory.path());
  // +=========================================================================+
  // | [>] condition_case                                           ( struct ) |
  // +-------------------------------------------------------------------------+
  struct condition_case {
    std::string_view fields;
    std::string_view status;
  };
  const condition_case cases[] = {
      {"If-Match: *\r\n", "HTTP/1.1 200"},
      {"If-Match: \"unknown\"\r\n", "HTTP/1.1 412"},
      {"If-None-Match: *\r\n", "HTTP/1.1 304"},
      {"If-None-Match: \"unknown\"\r\n", "HTTP/1.1 200"},
      {"If-Match: \"unknown\"\r\nIf-None-Match: *\r\n", "HTTP/1.1 412"},
      {"Range: bytes=0-1\r\n", "HTTP/1.1 206"},
  };
  for (const auto& test : cases) {
    auto result = file_request(routes, "GET", "/file", test.fields);
    auto serialized = result.serialize();
    const std::string prefix(
        (std::string(serialized.head) + std::string(serialized.body)));
    DOBA_EXPECT(prefix.starts_with(test.status));
    if (test.status == "HTTP/1.1 304") {
      DOBA_EXPECT(!serialized.source);
      DOBA_EXPECT(prefix.find("Content-Length:") == prefix.npos);
    }
  }
  auto missing = file_request(routes, "GET", "/missing", "If-Match: *\r\n");
  DOBA_EXPECT(file_status(missing).starts_with("HTTP/1.1 404"));
}

// +===========================================================================+
// | [>] static file cache freshness                             ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "static file cache revalidates every request and retains old snapshots") {
  file_directory directory;
  directory.write("file.txt", "old");
  auto cached = std::make_shared<static_file_cache>();
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/", directory.path(), static_file_policies{.cache = cached});
  auto first = file_request(routes, "GET", "/file.txt");
  const auto tag = std::string(first.get_header("ETag").second);
  const auto timestamp = fs::last_write_time(directory.path() / "file.txt");
  directory.write("file.txt", "new");
  fs::last_write_time(directory.path() / "file.txt",
                      timestamp + std::chrono::seconds(2));
  auto fresh = file_request(routes, "GET", "/file.txt");
  DOBA_EXPECT(tag != fresh.get_header("ETag").second);
  DOBA_EXPECT_EQUAL(file_body(first), "old");
  DOBA_EXPECT_EQUAL(file_body(fresh), "new");
  fs::remove(directory.path() / "file.txt");
  auto missing = file_request(routes, "GET", "/file.txt");
  DOBA_EXPECT(file_status(missing).starts_with("HTTP/1.1 404"));
}

// +===========================================================================+
// | [>] static file replacement and conditional requests        ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "static file cache observes replacements before conditional evaluation") {
  file_directory directory;
  directory.write("file.txt", "old");
  auto cache = std::make_shared<static_file_cache>();
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/", directory.path(), static_file_policies{.cache = cache});
  auto first = file_request(routes, "GET", "/file.txt");
  const auto tag = first.get_header("ETag").second;
  const auto timestamp = fs::last_write_time(directory.path() / "file.txt");
  fs::rename(directory.path() / "file.txt", directory.path() / "previous");
  directory.write("file.txt", "new");
  fs::last_write_time(directory.path() / "file.txt", timestamp);
  auto next = file_request(routes, "GET", "/file.txt",
                           "If-None-Match: " + tag + "\r\n");
  DOBA_EXPECT(next.get_header("ETag").second != tag);
  auto wire = next.serialize();
  DOBA_EXPECT(wire.head.starts_with("HTTP/1.1 200"));
  std::string bytes;
  if (wire.source) wire.source->read_all(bytes);
  DOBA_EXPECT_EQUAL(bytes, "new");
  DOBA_EXPECT_EQUAL(file_body(first), "old");
  auto head = file_request(routes, "HEAD", "/file.txt");
  DOBA_EXPECT(head.get_header("ETag").second != tag);
  auto old_match =
      file_request(routes, "GET", "/file.txt", "If-Match: " + tag + "\r\n");
  DOBA_EXPECT(file_status(old_match).starts_with("HTTP/1.1 412"));
  auto old_range =
      file_request(routes, "GET", "/file.txt",
                   "Range: bytes=0-0\r\nIf-Range: " + tag + "\r\n");
  DOBA_EXPECT_EQUAL(file_body(old_range), "new");
}

// +===========================================================================+
// | [>] compressed file replacement                             ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static file cache revalidates encoded variants and SPA fallback") {
  file_directory directory;
  directory.write("app.js", "identity");
  directory.write("app.js.br", "old");
  directory.write("fallback.html", "first");
  auto cache = std::make_shared<static_file_cache>();
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/", directory.path(),
      static_file_policies{.cache = cache,
                           .precompressed = true,
                           .spa_fallback = "fallback.html"});
  auto encoded =
      file_request(routes, "GET", "/app.js", "Accept-Encoding: br\r\n");
  auto fallback = file_request(routes, "GET", "/missing");
  const auto encoded_time = fs::last_write_time(directory.path() / "app.js.br");
  const auto fallback_time =
      fs::last_write_time(directory.path() / "fallback.html");
  directory.write("app.js.br", "new");
  directory.write("fallback.html", "other");
  fs::last_write_time(directory.path() / "app.js.br",
                      encoded_time + std::chrono::seconds(2));
  fs::last_write_time(directory.path() / "fallback.html",
                      fallback_time + std::chrono::seconds(2));
  auto next = file_request(routes, "GET", "/app.js", "Accept-Encoding: br\r\n");
  auto next_fallback = file_request(routes, "GET", "/missing");
  DOBA_EXPECT_EQUAL(file_body(next), "new");
  DOBA_EXPECT_EQUAL(file_body(next_fallback), "other");
  DOBA_EXPECT_EQUAL(file_body(encoded), "old");
  DOBA_EXPECT_EQUAL(file_body(fallback), "first");
  fs::remove(directory.path() / "app.js.br");
  auto identity =
      file_request(routes, "GET", "/app.js", "Accept-Encoding: br\r\n");
  DOBA_EXPECT_EQUAL(file_body(identity), "identity");
}

// +===========================================================================+
// | [>] cached file resize                                      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static file cache observes in-place size changes immediately") {
  file_directory directory;
  directory.write("file", "old");
  auto cache = std::make_shared<static_file_cache>();
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/", directory.path(), static_file_policies{.cache = cache});
  auto first = file_request(routes, "GET", "/file");
  directory.write("file", "longer");
  auto next = file_request(routes, "GET", "/file");
  DOBA_EXPECT_EQUAL(file_body(first), "old");
  DOBA_EXPECT_EQUAL(file_body(next), "longer");
}

// +===========================================================================+
// | [>] cached file with unchanged size and modification time   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "static file cache observes replacement with unchanged size and mtime") {
  file_directory directory;
  std::string body(16385, 'x');
  directory.write("file", body);
  const auto timestamp = fs::last_write_time(directory.path() / "file");
  auto cache = std::make_shared<static_file_cache>();
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/", directory.path(), static_file_policies{.cache = cache});
  auto first = file_request(routes, "GET", "/file");
  const auto tag = first.get_header("ETag").second;
  body.back() = 'z';
  fs::rename(directory.path() / "file", directory.path() / "previous");
  directory.write("file", body);
  fs::last_write_time(directory.path() / "file", timestamp);
  auto next =
      file_request(routes, "GET", "/file", "If-None-Match: " + tag + "\r\n");
  DOBA_EXPECT(next.get_header("ETag").second != tag);
  DOBA_EXPECT_EQUAL(file_body(next), body);
  auto range = file_request(routes, "GET", "/file", "Range: bytes=-1\r\n");
  DOBA_EXPECT_EQUAL(file_body(range), "z");
  body.back() = 'x';
  DOBA_EXPECT_EQUAL(file_body(first), body);
}

// +===========================================================================+
// | [>] cached file attribute changes                           ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "static file cache reloads changed attributes even for identical bytes") {
  file_directory directory;
  directory.write("file", "same");
  auto cache = std::make_shared<static_file_cache>();
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/", directory.path(), static_file_policies{.cache = cache});
  auto first = file_request(routes, "GET", "/file");
  const auto tag = first.get_header("ETag").second;
  const auto root_key = fs::canonical(directory.path()).generic_u8string();
  std::string key(root_key.begin(), root_key.end());
  key += '\0';
  key += "file";
  const auto original = cache->find(key);
  DOBA_EXPECT(original != nullptr);
  auto unchanged = file_request(routes, "GET", "/file");
  DOBA_EXPECT(cache->find(key) == original);
  const auto path = directory.path() / "file";
  const auto timestamp = fs::last_write_time(path);
  fs::last_write_time(path, timestamp + std::chrono::seconds(2));
  auto modified = file_request(routes, "GET", "/file");
  const auto reloaded = cache->find(key);
  DOBA_EXPECT(reloaded != nullptr);
  DOBA_EXPECT(reloaded != original);
  DOBA_EXPECT_EQUAL(modified.get_header("ETag").second, tag);
  const auto original_permissions = fs::status(path).permissions();
  fs::permissions(
      path,
      fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write,
      fs::perm_options::remove);
  auto permissions = file_request(routes, "GET", "/file");
  // Restore write permissions before checks, so Windows cleanup works too.
  fs::permissions(path, original_permissions);
  DOBA_EXPECT(cache->find(key) != reloaded);
  DOBA_EXPECT_EQUAL(permissions.get_header("ETag").second, tag);
  DOBA_EXPECT_EQUAL(file_body(first), "same");
  DOBA_EXPECT_EQUAL(file_body(unchanged), "same");
  DOBA_EXPECT_EQUAL(file_body(modified), "same");
  DOBA_EXPECT_EQUAL(file_body(permissions), "same");
}

// +===========================================================================+
// | [>] cached directory replaced by a link                     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static file cache rejects a directory link after warming") {
  file_directory directory;
  file_directory outside;
  fs::create_directory(directory.path() / "sub");
  directory.write("sub/file", "inside");
  outside.write("file", "outside");
  auto cache = std::make_shared<static_file_cache>();
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/", directory.path(), static_file_policies{.cache = cache});
  auto warm = file_request(routes, "GET", "/sub/file");
  const auto root = fs::canonical(directory.path()).generic_u8string();
  const auto key = std::string(root.begin(), root.end()) + '\0' + "sub/file";
  DOBA_EXPECT(cache->find(key) != nullptr);
  fs::rename(directory.path() / "sub", directory.path() / "previous");
  const auto link = directory.path() / "sub";
  martianlabs::doba::tests::unit::create_directory_link(link, outside.path());
  auto denied = file_request(routes, "GET", "/sub/file");
  DOBA_EXPECT(file_status(denied).starts_with("HTTP/1.1 403"));
  DOBA_EXPECT_EQUAL(file_body(warm), "inside");
  DOBA_EXPECT(!cache->find(key));
  fs::remove(link);
}

// +===========================================================================+
// | [>] static file cache isolates roots and evicts within the  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "static file cache isolates roots and evicts within the resident budget") {
  file_directory a, b;
  a.write("file", "first");
  b.write("file", "other");
  auto cached = std::make_shared<static_file_cache>(
      martianlabs::doba::common::cache_policies{
          .max_cost = sizeof(static_file_representation) + 66 + 5});
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/a", a.path(), static_file_policies{.cache = cached});
  routes.add_controller<static_file_server>(
      "/b", b.path(), static_file_policies{.cache = cached});
  auto first = file_request(routes, "GET", "/a/file");
  auto second = file_request(routes, "GET", "/b/file");
  DOBA_EXPECT(!first.get_header("ETag").second.starts_with("W/"));
  DOBA_EXPECT(!second.get_header("ETag").second.starts_with("W/"));
  DOBA_EXPECT_EQUAL(file_body(first), "first");
  DOBA_EXPECT_EQUAL(file_body(second), "other");
  const auto root_a = fs::canonical(a.path()).generic_u8string();
  const auto root_b = fs::canonical(b.path()).generic_u8string();
  const auto key_a = std::string(root_a.begin(), root_a.end()) + '\0' + "file";
  const auto key_b = std::string(root_b.begin(), root_b.end()) + '\0' + "file";
  DOBA_EXPECT(!cached->find(key_a));
  DOBA_EXPECT(cached->find(key_b) != nullptr);
  cached->clear();
  DOBA_EXPECT(!cached->find(key_b));
}

// +===========================================================================+
// | [>] static files implement validators dates and             ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "static files implement validators dates and precondition precedence") {
  file_directory directory;
  directory.write("file", "abc");
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/", directory.path(),
      static_file_policies{.cache = std::make_shared<static_file_cache>(),
                           .cache_control = "public, max-age=60"});
  auto original = file_request(routes, "GET", "/file");
  const auto tag = std::string(original.get_header("ETag").second);
  DOBA_EXPECT_EQUAL(
      tag,
      "\"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad\"");
  const auto date = std::string(original.get_header("Last-Modified").second);
  // +=========================================================================+
  // | [>] check                                                    ( struct ) |
  // +-------------------------------------------------------------------------+
  struct check {
    std::string headers;
    std::string_view status;
  };
  const check cases[] = {
      {"If-None-Match: W/" + tag + "\r\n", "304"},
      {"If-None-Match: \"a,b\", " + tag + "\r\n", "304"},
      {"If-None-Match: , , " + tag + "\r\n", "304"},
      {"If-Match: " + tag + "\r\n", "200"},
      {"If-Match: W/" + tag + "\r\n", "412"},
      {"If-Match: \"missing\"\r\nIf-None-Match: " + tag + "\r\n", "412"},
      {"If-Modified-Since: " + date + "\r\n", "304"},
      {"If-None-Match: \"missing\"\r\nIf-Modified-Since: " + date + "\r\n",
       "200"},
      {"If-None-Match: \r\nIf-Modified-Since: " + date + "\r\n", "200"},
      {"If-Unmodified-Since: Sun, 06 Nov 1994 08:49:37 GMT\r\n", "412"},
      {"If-Match: " + tag +
           "\r\nIf-Unmodified-Since: Sun, 06 Nov 1994 08:49:37 GMT\r\n",
       "200"},
      {"If-Modified-Since: Sun, 31 Feb 2027 08:49:37 GMT\r\n", "200"},
  };
  for (const auto& test : cases) {
    auto result = file_request(routes, "GET", "/file", test.headers);
    DOBA_EXPECT(file_status(result).starts_with("HTTP/1.1 " +
                                                std::string(test.status)));
    DOBA_EXPECT_EQUAL(result.get_header("ETag").second, tag);
    DOBA_EXPECT_EQUAL(result.get_header("Cache-Control").second,
                      "public, max-age=60");
  }
}

// +===========================================================================+
// | [>] static file helpers support HTTP dates and content      ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "static file helpers support HTTP dates and content hash boundaries") {
  using namespace martianlabs::doba::protocol::http::v11::detail;
  for (const auto stamp :
       {"Sun, 06 Nov 1994 08:49:37 GMT", "Sunday, 06-Nov-94 08:49:37 GMT",
        "Sun Nov  6 08:49:37 1994"}) {
    const auto parsed = static_file_time(stamp);
    DOBA_EXPECT(parsed.has_value());
    DOBA_EXPECT_EQUAL(*parsed, 784111777);
  }
  for (const auto invalid :
       {"", "Sun, 31 Feb 1994 08:49:37 GMT", "Sun, 06 Nov 1994 25:49:37 GMT"}) {
    DOBA_EXPECT(!static_file_time(invalid).has_value());
  }
  DOBA_EXPECT_EQUAL(date_server::format(784111777),
                    "Sun, 06 Nov 1994 08:49:37 GMT");
  DOBA_EXPECT_EQUAL(
      static_file_etag(""),
      "\"e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855\"");
  DOBA_EXPECT_EQUAL(
      static_file_etag(std::string(64, 'a')),
      "\"ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb\"");
  const std::pair<std::size_t, std::string_view> boundaries[] = {
      {55,
       "\"9f4390f8d30c2dd92ec9f095b65e2b9ae9b0a925a5258e241c9f1e910f734318\""},
      {56,
       "\"b35439a4ac6f0948b6d6f9e3c6af0f5f590ce20f1bde7090ef7970686ec6738a\""},
      {63,
       "\"7d3e74a05d7db15bce4ad9ec0658ea98e3f06eeecf16b4c6fff2da457ddc2f34\""},
      {65,
       "\"635361c48bb9eab14198e76ea8ab7f1a41685d6ad62aa9146d301d4f17eb0ae0\""},
  };
  for (const auto& [size, expected] : boundaries) {
    DOBA_EXPECT_EQUAL(static_file_etag(std::string(size, 'a')), expected);
  }
}

// +===========================================================================+
// | [>] static file ranges work for cached and streamed         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static file ranges work for cached and streamed representations") {
  for (bool cache_enabled : {false, true}) {
    file_directory directory;
    directory.write("file", "0123456789");
    directory.write("empty", "");
    router<request, response> routes;
    routes.add_controller<static_file_server>(
        "/", directory.path(),
        static_file_policies{
            .cache = cache_enabled ? std::make_shared<static_file_cache>()
                                   : nullptr});
    // +=======================================================================+
    // | [>] range_case                                             ( struct ) |
    // +-----------------------------------------------------------------------+
    struct range_case {
      std::string_view range, status, body, content_range;
    };
    const range_case cases[] = {
        {"bytes=2-4", "206", "234", "bytes 2-4/10"},
        {"bytes=8-", "206", "89", "bytes 8-9/10"},
        {"bytes=-3", "206", "789", "bytes 7-9/10"},
        {"bytes=0-999", "206", "0123456789", "bytes 0-9/10"},
        {"BYTES=2-3", "206", "23", "bytes 2-3/10"},
        {"bytes=10-", "416", "", "bytes */10"},
        {"bytes=-0", "416", "", "bytes */10"},
        {"bytes=4-2", "200", "0123456789", ""},
        {"other=0-1", "200", "0123456789", ""},
        {"bytes=0-1,4-5", "200", "0123456789", ""},
        {"bytes=999999999999999999999999-", "200", "0123456789", ""},
    };
    for (const auto& test : cases) {
      auto result = file_request(routes, "GET", "/file",
                                 "Range: " + std::string(test.range) + "\r\n");
      if (test.content_range.empty()) {
        DOBA_EXPECT(!result.has_header("Content-Range"));
      } else {
        DOBA_EXPECT_EQUAL(result.get_header("Content-Range").second,
                          test.content_range);
      }
      auto wire = result.serialize();
      DOBA_EXPECT(
          wire.head.starts_with("HTTP/1.1 " + std::string(test.status)));
      DOBA_EXPECT_EQUAL(result.get_header("Content-Length").second,
                        std::to_string(test.body.size()));
      std::string body(wire.body);
      if (wire.source) {
        wire.source->read_all(body);
        DOBA_EXPECT(wire.source->eof() && !wire.source->failed());
      }
      DOBA_EXPECT_EQUAL(body, test.body);
    }
    auto head = file_request(routes, "HEAD", "/file", "Range: bytes=2-4\r\n");
    DOBA_EXPECT_EQUAL(head.get_header("Content-Length").second, "10");
    DOBA_EXPECT(!head.has_header("Content-Range"));
    auto head_wire = head.serialize();
    DOBA_EXPECT(head_wire.head.starts_with("HTTP/1.1 200 OK\r\n"));
    DOBA_EXPECT(head_wire.body.empty());
    DOBA_EXPECT(!head_wire.source);
    auto empty = file_request(routes, "GET", "/empty", "Range: bytes=0-\r\n");
    DOBA_EXPECT(file_status(empty).starts_with("HTTP/1.1 416"));
    auto original = file_request(routes, "GET", "/file");
    const auto tag = std::string(original.get_header("ETag").second);
    auto conditional =
        file_request(routes, "GET", "/file",
                     "Range: bytes=1-2\r\nIf-Range: " + tag + "\r\n");
    DOBA_EXPECT_EQUAL(file_body(conditional),
                      cache_enabled ? "12" : "0123456789");
  }
}

// +===========================================================================+
// | [>] static files negotiate compressed variants and enforce  ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static files negotiate compressed variants and enforce exclusions") {
  file_directory directory;
  directory.write("app.js", "identity");
  directory.write("app.js.br", "brotli");
  directory.write("app.js.gz", "gzip");
  directory.write(".env", "secret");
  fs::create_directory(directory.path() / "private");
  directory.write("private/key", "secret");
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/", directory.path(),
      static_file_policies{.cache = std::make_shared<static_file_cache>(),
                           .precompressed = true,
                           .excluded = {"private"}});
  // +=========================================================================+
  // | [>] variant_case                                             ( struct ) |
  // +-------------------------------------------------------------------------+
  struct variant_case {
    std::string_view accept, body, coding;
  };
  const variant_case cases[] = {{"br, gzip", "brotli", "br"},
                                {"gzip", "gzip", "gzip"},
                                {"br;q=0, gzip;q=0.5", "identity", ""},
                                {"br;q=0.5, identity;q=0", "brotli", "br"},
                                {"*;q=0, gzip;q=1", "gzip", "gzip"},
                                {"", "identity", ""}};
  for (const auto& test : cases) {
    auto result =
        file_request(routes, "GET", "/app.js",
                     "Accept-Encoding: " + std::string(test.accept) + "\r\n");
    DOBA_EXPECT_EQUAL(result.get_header("Content-Type").second,
                      "text/javascript");
    if (!test.coding.empty()) {
      DOBA_EXPECT_EQUAL(result.get_header("Content-Encoding").second,
                        test.coding);
    } else {
      DOBA_EXPECT(!result.has_header("Content-Encoding"));
    }
    DOBA_EXPECT_EQUAL(result.get_header("Vary").second, "Accept-Encoding");
    DOBA_EXPECT_EQUAL(file_body(result), test.body);
  }
  auto unacceptable =
      file_request(routes, "GET", "/app.js", "Accept-Encoding: *;q=0\r\n");
  DOBA_EXPECT(file_status(unacceptable).starts_with("HTTP/1.1 406"));
  directory.write("plain.txt", "plain");
  auto unavailable = file_request(routes, "GET", "/plain.txt",
                                  "Accept-Encoding: br, identity;q=0\r\n");
  DOBA_EXPECT(file_status(unavailable).starts_with("HTTP/1.1 406"));
  directory.write("only.txt.gz", "only gzip");
  auto only_variant = file_request(routes, "GET", "/only.txt",
                                   "Accept-Encoding: gzip;q=0.5\r\n");
  DOBA_EXPECT_EQUAL(file_body(only_variant), "only gzip");
  for (auto path : {"/.env", "/private/key", "/%2eenv", "/../app.js"}) {
    auto forbidden = file_request(routes, "GET", path);
    DOBA_EXPECT(file_status(forbidden).starts_with("HTTP/1.1 403"));
  }
}

// +===========================================================================+
// | [>] static files offer optional index redirects SPA and     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "static files offer optional index redirects SPA and MIME overrides") {
  file_directory directory;
  fs::create_directory(directory.path() / "sub");
  directory.write("sub/index.html", "index");
  directory.write("fallback.html", "spa");
  directory.write("data.custom", "custom");
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/files", directory.path(),
      static_file_policies{
          .redirect_directories = true,
          .index_file = "index.html",
          .spa_fallback = "fallback.html",
          .mime_types = {{".custom", "application/x-custom"}}});
  auto redirect = file_request(routes, "GET", "/files/sub?x=hello%20world");
  DOBA_EXPECT(file_status(redirect).starts_with("HTTP/1.1 301"));
  DOBA_EXPECT_EQUAL(redirect.get_header("Location").second,
                    "/files/sub/?x=hello%20world");
  auto mount = file_request(routes, "GET", "/files");
  DOBA_EXPECT_EQUAL(mount.get_header("Location").second, "/files/");
  auto index = file_request(routes, "GET", "/files/sub/");
  DOBA_EXPECT_EQUAL(file_body(index), "index");
  auto spa = file_request(routes, "GET", "/files/missing");
  DOBA_EXPECT_EQUAL(file_body(spa), "spa");
  auto mime = file_request(routes, "GET", "/files/data.custom");
  DOBA_EXPECT_EQUAL(mime.get_header("Content-Type").second,
                    "application/x-custom");
}

// +===========================================================================+
// | [>] directory redirects escape decoded paths                ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static redirects escape paths and preserve encoded query values") {
  file_directory directory;
  fs::create_directory(directory.path() / "a b");
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/files", directory.path(),
      static_file_policies{.redirect_directories = true});
  auto result = file_request(routes, "GET", "/files/a%20b?q=one%20two&x=a%2Fb");
  DOBA_EXPECT(file_status(result).starts_with("HTTP/1.1 301"));
  DOBA_EXPECT_EQUAL(result.get_header("Location").second,
                    "/files/a%20b/?q=one%20two&x=a%2Fb");
}

// +===========================================================================+
// | [>] static file cache revalidates changes and large files   ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "static file cache revalidates changes and large files preserve direct "
    "reading") {
  file_directory directory;
  directory.write("small", "old");
  directory.write("large", "long");
  auto cached = std::make_shared<static_file_cache>();
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/", directory.path(),
      static_file_policies{.cache = cached, .max_cached_file_size = 3});
  auto old = file_request(routes, "GET", "/small");
  const auto tag = old.get_header("ETag").second;
  const auto timestamp = fs::last_write_time(directory.path() / "small");
  directory.write("small", "new");
  fs::last_write_time(directory.path() / "small",
                      timestamp + std::chrono::seconds(2));
  auto fresh = file_request(routes, "GET", "/small");
  DOBA_EXPECT(fresh.get_header("ETag").second != tag);
  DOBA_EXPECT_EQUAL(file_body(old), "old");
  DOBA_EXPECT_EQUAL(file_body(fresh), "new");
  auto large = file_request(routes, "GET", "/large");
  directory.write("large", "edit");
  DOBA_EXPECT(large.get_header("ETag").second.starts_with("W/"));
  DOBA_EXPECT_EQUAL(file_body(large), "edit");
}

// +===========================================================================+
// | [>] missing files preserve unrelated cache hits             ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static file cache keeps hits after requests for missing files") {
  file_directory directory;
  directory.write("file", "first");
  auto cache = std::make_shared<static_file_cache>();
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/", directory.path(), static_file_policies{.cache = cache});
  auto first = file_request(routes, "GET", "/file");
  const auto root_key = fs::canonical(directory.path()).generic_u8string();
  std::string key(root_key.begin(), root_key.end());
  key += '\0';
  key += "file";
  const auto original = cache->find(key);
  DOBA_EXPECT(original != nullptr);
  auto missing = file_request(routes, "GET", "/missing");
  DOBA_EXPECT(file_status(missing).starts_with("HTTP/1.1 404"));
  auto next = file_request(routes, "GET", "/file");
  DOBA_EXPECT(cache->find(key) == original);
  DOBA_EXPECT_EQUAL(file_body(first), "first");
  DOBA_EXPECT_EQUAL(file_body(next), "first");
}

// +===========================================================================+
// | [>] variant selection follows newly published files         ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST(
    "static variants detect added removed and replaced files immediately") {
  file_directory directory;
  fs::create_directory(directory.path() / "nested");
  directory.write("nested/asset.webp", "identity");
  auto cache = std::make_shared<static_file_cache>();
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/", directory.path(),
      static_file_policies{.cache = cache, .precompressed = true});
  const auto get = [&] {
    return file_request(routes, "GET", "/nested/asset.webp",
                        "Accept-Encoding: br, gzip\r\n");
  };
  for (int i = 0; i < 3; ++i) {
    auto plain = get();
    DOBA_EXPECT_EQUAL(file_body(plain), "identity");
  }
  directory.write("nested/asset.webp.gz", "gzip");
  auto gzip = get();
  DOBA_EXPECT_EQUAL(gzip.get_header("Content-Encoding").second, "gzip");
  DOBA_EXPECT_EQUAL(file_body(gzip), "gzip");
  directory.write("nested/asset.webp.br", "brotli");
  auto brotli = get();
  DOBA_EXPECT_EQUAL(brotli.get_header("Content-Encoding").second, "br");
  DOBA_EXPECT_EQUAL(file_body(brotli), "brotli");
  const auto timestamp =
      fs::last_write_time(directory.path() / "nested/asset.webp.br");
  fs::rename(directory.path() / "nested/asset.webp.br",
             directory.path() / "previous");
  directory.write("nested/asset.webp.br", "update");
  fs::last_write_time(directory.path() / "nested/asset.webp.br", timestamp);
  auto updated = get();
  DOBA_EXPECT_EQUAL(file_body(updated), "update");
  fs::remove(directory.path() / "nested/asset.webp.br");
  auto fallback = get();
  DOBA_EXPECT_EQUAL(file_body(fallback), "gzip");
  fs::rename(directory.path() / "nested", directory.path() / "old-directory");
  fs::create_directory(directory.path() / "nested");
  directory.write("nested/asset.webp", "new-root");
  directory.write("nested/asset.webp.br", "new-variant");
  auto replaced = get();
  DOBA_EXPECT_EQUAL(file_body(replaced), "new-variant");
}

// +===========================================================================+
// | [>] cached HTTP dates preserve future timestamp clamping    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("static cached dates never advertise a future last modified time") {
  file_directory directory;
  directory.write("file", "contents");
  fs::last_write_time(
      directory.path() / "file",
      fs::file_time_type::clock::now() + std::chrono::hours(24));
  router<request, response> routes;
  routes.add_controller<static_file_server>(
      "/", directory.path(),
      static_file_policies{.cache = std::make_shared<static_file_cache>()});
  const auto before = std::chrono::duration_cast<std::chrono::seconds>(
                          std::chrono::system_clock::now().time_since_epoch())
                          .count();
  for (int i = 0; i < 2; ++i) {
    auto result = file_request(routes, "HEAD", "/file");
    std::tm parsed{};
    std::istringstream stamp(result.get_header("Last-Modified").second);
    stamp.imbue(std::locale::classic());
    stamp >> std::get_time(&parsed, "%a, %d %b %Y %H:%M:%S GMT");
    DOBA_EXPECT(!stamp.fail());
    const auto day = std::chrono::year_month_day(
        std::chrono::year(parsed.tm_year + 1900),
        std::chrono::month(static_cast<unsigned>(parsed.tm_mon + 1)),
        std::chrono::day(static_cast<unsigned>(parsed.tm_mday)));
    DOBA_EXPECT(day.ok());
    const auto modified =
        std::chrono::duration_cast<std::chrono::seconds>(
            (std::chrono::sys_days(day) + std::chrono::hours(parsed.tm_hour) +
             std::chrono::minutes(parsed.tm_min) +
             std::chrono::seconds(parsed.tm_sec))
                .time_since_epoch())
            .count();
    const auto after = std::chrono::duration_cast<std::chrono::seconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    DOBA_EXPECT(modified >= before && modified <= after);
  }
}

// +===========================================================================+
// | [>] registered static callbacks reject a different mount    ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("registered static callbacks reject a different mount prefix") {
  file_directory directory;
  directory.write("file.txt", "public contents");
  static_file_server files("/assets", directory.path());
  captured_static_routes callbacks;
  files.register_routes(callbacks);
  DOBA_EXPECT(callbacks.get != nullptr);
  for (const auto path : {"/assets/file.txt", "/public/file.txt"}) {
    // Both prefixes have the same length and the suffix exists. Skipping the
    // prefix guard would expose the canary, rather than accidentally return
    // 404.
    const std::string wire =
        std::string("GET ") + path + " HTTP/1.1\r\nHost: local\r\n\r\n";
    decoder<request, response> parser;
    std::string_view input(wire);
    auto parsed = parser.deserialize(input);
    DOBA_EXPECT(
        parsed.code ==
        martianlabs::doba::protocol::deserialization_status::kSucceeded);
    DOBA_EXPECT(parsed.request.has_value());
    response result;
    (files.*callbacks.get)(*parsed.request, result);
    const bool mounted = std::string_view(path).starts_with("/assets/");
    auto serialized = result.serialize();
    DOBA_EXPECT(serialized.head.starts_with(
        mounted ? "HTTP/1.1 200 OK\r\n" : "HTTP/1.1 404 Not Found\r\n"));
    std::string body(serialized.body);
    if (serialized.source) {
      serialized.source->read_all(body);
      DOBA_EXPECT(serialized.source->eof() && !serialized.source->failed());
    }
    DOBA_EXPECT_EQUAL(body, mounted ? "public contents" : "");
    DOBA_EXPECT_EQUAL(result.get_header("Content-Length").second,
                      std::to_string(body.size()));
  }
}

// +===========================================================================+
// | [>] missing SPA fallback returns 404 and recovers after     ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("missing SPA fallback returns 404 and recovers after publication") {
  for (bool cached : {false, true}) {
    file_directory directory;
    directory.write("fallback.html", "initial");
    router<request, response> routes;
    routes.add_controller<static_file_server>(
        "/", directory.path(),
        static_file_policies{
            .cache = cached ? std::make_shared<static_file_cache>() : nullptr,
            .spa_fallback = "fallback.html"});
    for (unsigned phase = 0; phase < 3; ++phase) {
      if (phase == 1) {
        DOBA_EXPECT(fs::remove(directory.path() / "fallback.html"));
      } else if (phase == 2) {
        directory.write("fallback.html", "recovered");
      }
      auto reply = file_request(routes, "GET", "/missing");
      auto wire = reply.serialize();
      const auto expected = phase == 0   ? "initial"
                            : phase == 1 ? ""
                                         : "recovered";
      DOBA_EXPECT(wire.head.starts_with(
          phase == 1 ? "HTTP/1.1 404 Not Found\r\n" : "HTTP/1.1 200 OK\r\n"));
      std::string body(wire.body);
      if (wire.source) {
        wire.source->read_all(body);
        DOBA_EXPECT(wire.source->eof() && !wire.source->failed());
      }
      DOBA_EXPECT_EQUAL(body, expected);
      DOBA_EXPECT_EQUAL(reply.get_header("Content-Length").second,
                        std::to_string(std::string_view(expected).size()));
    }
  }
}
