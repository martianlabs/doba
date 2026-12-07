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

#include <algorithm>
#include <array>
#include <barrier>
#include <future>
#include <numeric>
#ifdef DOBA_TOOL_TLS
#include <openssl/pem.h>
#endif
#ifdef DOBA_TOOL_LIBDEFLATE
#include <libdeflate.h>
#endif

#include "../../helpers/tool_json.h"
#include "../../helpers/tool_peer.h"
#include "../../helpers/tool_process.h"
#include "../../helpers/tool_response.h"
#ifdef __linux__
#include <sched.h>
#endif

using namespace martianlabs::doba::tests::tools;

#ifdef DOBA_TOOL_TLS
// +===========================================================================+
// | [>] certificate                                              ( function ) |
// +---------------------------------------------------------------------------+
static void certificate(const fs::path& folder) {
  std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key(
      EVP_PKEY_Q_keygen(nullptr, nullptr, "RSA", 2048), EVP_PKEY_free);
  std::unique_ptr<X509, decltype(&X509_free)> cert(X509_new(), X509_free);
  require(key && cert, "Cannot allocate test certificate");
  require(X509_set_version(cert.get(), 2) == 1 &&
              ASN1_INTEGER_set(X509_get_serialNumber(cert.get()), 1) == 1 &&
              X509_gmtime_adj(X509_getm_notBefore(cert.get()), -60) &&
              X509_gmtime_adj(X509_getm_notAfter(cert.get()), 3600) &&
              X509_set_pubkey(cert.get(), key.get()) == 1,
          "Cannot initialize test certificate");
  auto* name = X509_get_subject_name(cert.get());
  require(X509_NAME_add_entry_by_txt(
              name, "CN", MBSTRING_ASC,
              reinterpret_cast<const unsigned char*>("localhost"), -1, -1,
              0) == 1 &&
              X509_set_issuer_name(cert.get(), name) == 1 &&
              X509_sign(cert.get(), key.get(), EVP_sha256()) > 0,
          "Cannot sign test certificate");
  std::unique_ptr<BIO, decltype(&BIO_free)> output(BIO_new(BIO_s_mem()),
                                                   BIO_free);
  require(output && PEM_write_bio_PrivateKey(output.get(), key.get(), nullptr,
                                             nullptr, 0, nullptr, nullptr) == 1,
          "Cannot encode test key");
  char* data = nullptr;
  auto size = BIO_get_mem_data(output.get(), &data);
  require(size > 0, "Empty test key");
  write(folder / "server.key",
        std::string_view(data, static_cast<size_t>(size)));
  require(BIO_reset(output.get()) == 1 &&
              PEM_write_bio_X509(output.get(), cert.get()) == 1,
          "Cannot encode test certificate");
  size = BIO_get_mem_data(output.get(), &data);
  require(size > 0, "Empty test certificate");
  write(folder / "server.crt",
        std::string_view(data, static_cast<size_t>(size)));
}
#endif

// +===========================================================================+
// | [>] post                                                     ( function ) |
// +---------------------------------------------------------------------------+
static std::string post(const std::string& path, const std::string& body,
                        bool chunked = false) {
  std::string head = "POST " + path + " HTTP/1.1\r\nHost: local\r\n";
  if (!chunked) {
    return head + "Content-Length: " + std::to_string(body.size()) +
           "\r\n\r\n" + body;
  }
  std::ostringstream size;
  size << std::hex << body.size();
  return head + "Transfer-Encoding: chunked\r\n\r\n" + size.str() + "\r\n" +
         body + "\r\n0\r\n\r\n";
}

// +===========================================================================+
// | [>] delay                                                    ( function ) |
// +---------------------------------------------------------------------------+
static double delay(uint16_t port, int milliseconds,
                    std::barrier<>* barrier = nullptr) {
  std::unique_ptr<peer> connection;
  try {
    connection = std::make_unique<peer>(port);
    connection->timeout(15s);
  } catch (...) {
    if (barrier) barrier->arrive_and_drop();
    throw;
  }
  if (barrier) barrier->arrive_and_wait();
  auto start = clock::now();
  connection->send(request("/delay/" + std::to_string(milliseconds)));
  auto value = response(*connection, true);
  auto elapsed = clock::now() - start;
  require(value.status == 200 && value.body == std::to_string(milliseconds) &&
              value.headers.at("content-type") == "text/plain",
          "Dynamic delay mismatch");
  require(elapsed >= std::chrono::milliseconds(milliseconds),
          "Dynamic delay completed before its deadline");
  return std::chrono::duration<double>(elapsed).count();
}

// +===========================================================================+
// | [>] verify                                                   ( function ) |
// +---------------------------------------------------------------------------+
static void verify(uint16_t port) {
  std::random_device entropy;
  std::mt19937 random(entropy());
  std::uniform_int_distribution<int> integer(-100000, 100000);
  {
    peer connection(port);
    for (int mode = 0; mode < 3; ++mode) {
      for (int index = 0; index < 9; ++index) {
        int a = integer(random), b = integer(random), c = integer(random);
        auto path =
            "/baseline11?a=" + std::to_string(a) + "&b=" + std::to_string(b);
        connection.send(mode == 0 ? request(path)
                                  : post(path, std::to_string(c), mode == 2));
        expect_response(connection, 200, std::to_string(a + b + (mode ? c : 0)),
                        true);
      }
    }
    for (char byte : post("/baseline11?a=17&b=29", "31", true)) {
      connection.send(std::string_view(&byte, 1));
    }
    expect_response(connection, 200, "77", true);
    std::string pipeline;
    for (int index = 0; index < 16; ++index) pipeline += request("/pipeline");
    connection.send(pipeline);
    for (int index = 0; index < 16; ++index) {
      auto value = response(connection, true);
      require(value.status == 200 && value.body == "ok" &&
                  value.headers.at("content-type") == "text/plain",
              "Pipeline mismatch");
    }
    for (auto raw :
         {request("/baseline11?a=9223372036854775807&b=1"),
          request("/baseline11?a=-9223372036854775808&b=-1"),
          post("/baseline11?a=9223372036854775807&b=0", "1"),
          post("/baseline11?a=1&b=2", "not-an-integer"), request("/delay/-1"),
          request("/delay/60001"), request("/delay/not-a-number")}) {
      connection.send(raw);
      require(response(connection, true).status == 400,
              "Invalid driver input was accepted");
    }
    auto start = clock::now();
    connection.send(request("/delay/90") + request("/baseline11?a=11&b=23") +
                    request("/delay/10") + request("/pipeline"));
    for (auto expected : {"90", "34", "10", "ok"}) {
      expect_response(connection, 200, expected, true);
    }
    require(clock::now() - start >= 90ms, "Ordered batch completed too early");
  }
  delay(port, 0);
  std::vector<int> values(81);
  std::iota(values.begin(), values.end(), 10);
  std::shuffle(values.begin(), values.end(), random);
  for (int index = 0; index < 4; ++index) delay(port, values[index]);
  double short_delay = 1000;
  for (int index = 0; index < 3; ++index) {
    short_delay = std::min(short_delay, delay(port, 10));
  }
  require(delay(port, 500) - short_delay >= .3, "Fixed delay detected");
  std::vector<int> concurrent(400);
  std::iota(concurrent.begin(), concurrent.end(), 100);
  std::shuffle(concurrent.begin(), concurrent.end(), random);
  std::barrier barrier(33);
  std::vector<std::future<double>> futures;
  futures.reserve(32);
  // Reach the barrier even if connecting failed.
  try {
    for (int index = 0; index < 32; ++index) {
      futures.push_back(std::async(std::launch::async, [&, index] {
        return delay(port, concurrent[index], &barrier);
      }));
    }
  } catch (...) {
    // Release peers before cleanup waits for their futures.
    for (size_t missing = futures.size(); missing <= 32; ++missing) {
      barrier.arrive_and_drop();
    }
    throw;
  }
  barrier.arrive_and_wait();
  for (auto& future : futures) future.get();
}

// +===========================================================================+
// | [>] verify_spec                                              ( function ) |
// +---------------------------------------------------------------------------+
static void verify_spec(uint16_t port) {
  peer connection(port);
  connection.send(request("/spec"));
  auto get = response(connection, true);
  require(get.status == 200 && get.body == "spec ok" &&
              get.headers.at("content-type") == "text/plain",
          "Spec GET contract mismatch");
  // A following pipelined response detects any bytes wrongly sent for HEAD.
  connection.send("HEAD /spec HTTP/1.1\r\nHost: localhost\r\n\r\n" +
                  request("/spec"));
  std::string head;
  while (!head.ends_with("\r\n\r\n")) {
    auto byte = connection.receive(1);
    require(!byte.empty() && head.size() < 16384, "Truncated Spec HEAD");
    head += byte;
  }
  for (char& byte : head) {
    byte = static_cast<char>(std::tolower(static_cast<unsigned char>(byte)));
  }
  require(
      head.starts_with("http/1.1 200 ") &&
          head.find("\r\ncontent-length: 7\r\n") != std::string::npos &&
          head.find("\r\ncontent-type: text/plain\r\n") != std::string::npos,
      "Spec HEAD headers differ from GET");
  expect_response(connection, 200, "spec ok", true);
  connection.send(
      "OPTIONS /spec HTTP/1.1\r\nHost: localhost\r\n"
      "Content-Length: 4\r\n\r\njunk" +
      request("/spec"));
  auto options = response(connection, true);
  require(options.status == 200 &&
              options.headers.at("allow") == "GET, HEAD, POST, OPTIONS",
          "Spec OPTIONS contract mismatch");
  expect_response(connection, 200, "spec ok", true);
  std::string binary;
  for (int index = 0; index < 17000; ++index) {
    binary.push_back(static_cast<char>(index % 256));
  }
  for (bool chunked : {false, true}) {
    connection.send(post("/spec", binary, chunked));
    auto echo = response(connection, true);
    require(echo.status == 200 && echo.body == binary &&
                echo.headers.at("content-type") == "application/octet-stream",
            "Spec binary body was not echoed exactly");
  }
  connection.send(
      "POST /spec HTTP/1.1\r\nHost: localhost\r\n"
      "Content-Length: 0\r\n\r\n");
  expect_response(connection, 200, "", true);
  for (const std::string method : {"GET", "POST"}) {
    connection.send(method +
                    " /spec/headers HTTP/1.1\r\nHost: localhost\r\n"
                    "X-Probe: first\r\nX-Probe: second\r\n"
                    "Content-Length: 4\r\n\r\njunk" +
                    request("/spec"));
    auto headers = response(connection, true);
    require(headers.status == 200 &&
                headers.headers.at("content-type") == "text/plain" &&
                headers.body.find("X-Probe: first\n") != std::string::npos &&
                headers.body.find("X-Probe: second\n") != std::string::npos,
            "Spec header echo lost repeated fields");
    expect_response(connection, 200, "spec ok", true);
  }
  connection.send(post("/echo", binary, true));
  expect_response(connection, 200, binary, true);
}

// Exercise the held-connection wire contract at a small scale. Capacity and
// memory at one million connections require the official load generators.
// +===========================================================================+
// | [>] verify_held                                              ( function ) |
// +---------------------------------------------------------------------------+
static void verify_held(uint16_t port, uint16_t tls_port,
                        const fs::path& certificate) {
  std::vector<std::unique_ptr<peer>> connections;
  for (uint8_t octet : std::array<uint8_t, 2>{2, 160}) {
    connections.push_back(std::make_unique<peer>(port, octet));
  }
#ifdef DOBA_TOOL_TLS
  if (!certificate.empty()) {
    for (uint8_t octet : std::array<uint8_t, 2>{2, 32}) {
      auto connection = std::make_unique<peer>(tls_port, octet);
      connection->tls(certificate, TLS1_3_VERSION, "http/1.1");
      connections.push_back(std::move(connection));
    }
  }
#else
  (void)tls_port;
  (void)certificate;
#endif
  auto expect_sum = [](peer& connection, const std::string& path,
                       const std::string& sum) {
    connection.send(request(path));
    auto value = response(connection, true);
    require(value.status == 200 && value.body == sum &&
                value.headers.at("content-type") == "text/plain" &&
                (!value.headers.contains("connection") ||
                 value.headers.at("connection") != "close"),
            "Held-connection baseline mismatch");
  };
  for (auto& connection : connections) {
    expect_sum(*connection, "/baseline11?a=13&b=42", "55");
  }
  // The fleet sends once every four seconds; keep the same sessions alive
  // beyond that interval, then verify parsing and error recovery on them.
  std::this_thread::sleep_for(5100ms);
  std::mt19937 random(std::random_device{}());
  std::uniform_int_distribution<int> integer(-100000, 100000);
  for (auto& connection : connections) {
    expect_sum(*connection, "/baseline11?a=1&b=2", "3");
    for (int index = 0; index < 9; ++index) {
      const int a = integer(random), b = integer(random);
      expect_sum(
          *connection,
          "/baseline11?a=" + std::to_string(a) + "&b=" + std::to_string(b),
          std::to_string(a + b));
    }
    connection->send(request("/baseline11?a=9223372036854775807&b=1"));
    require(response(*connection, true).status == 400,
            "Held-connection baseline accepted overflow");
    for (char byte : request("/baseline11?a=-17&b=29")) {
      connection->send(std::string_view(&byte, 1));
    }
    expect_response(*connection, 200, "12", true);
  }
}

#ifdef DOBA_TOOL_LIBDEFLATE
// +===========================================================================+
// | [>] json_dataset                                             ( function ) |
// +---------------------------------------------------------------------------+
static json json_dataset() {
  json::array items;
  for (int i = 0; i < 137; ++i) {
    items.emplace_back(json::object{
        {"id", i + 1},
        {"name", "quote\" slash\\ tab\t caf\xc3\xa9"},
        {"category", "tools"},
        {"price", i + 2},
        {"quantity", i + 3},
        {"active", i % 2 == 0},
        {"tags", json::array{"first", "second\nline"}},
        {"rating",
         json::object{
             {"score", i}, {"count", i + 4}, {"label", "nested extension"}}},
        {"extension",
         json::object{{"values", json::array{1, true, nullptr}}}}});
  }
  return items;
}

// +===========================================================================+
// | [>] check_json                                               ( function ) |
// +---------------------------------------------------------------------------+
static void check_json(wire_response value, const json& source,
                       size_t requested, int multiplier, bool gzip) {
  require(value.status == 200 &&
              value.headers.at("content-type") == "application/json" &&
              value.headers.at("vary") == "Accept-Encoding",
          "JSON response headers mismatch");
  if (gzip) {
    require(value.headers.at("content-encoding") == "gzip",
            "Missing gzip encoding");
    auto* decoder = libdeflate_alloc_decompressor();
    require(decoder != nullptr, "Cannot allocate gzip decoder");
    std::string plain(1024 * 1024, '\0');
    size_t produced = 0;
    const auto status = libdeflate_gzip_decompress(
        decoder, value.body.data(), value.body.size(), plain.data(),
        plain.size(), &produced);
    libdeflate_free_decompressor(decoder);
    require(status == LIBDEFLATE_SUCCESS, "Invalid gzip response");
    plain.resize(produced);
    value.body = std::move(plain);
  } else {
    require(!value.headers.contains("content-encoding"),
            "Unexpected JSON compression");
  }
  const auto count = std::min(requested, source.items().size());
  json::array items;
  for (size_t i = 0; i < count; ++i) {
    auto item = source.items()[i];
    item["total"] =
        item["price"].number() * item["quantity"].number() * multiplier;
    items.push_back(std::move(item));
  }
  const json expected(
      json::object{{"items", std::move(items)}, {"count", count}});
  require(json::parse(value.body).dump() == expected.dump(),
          "JSON fields, extensions or totals mismatch");
}

// +===========================================================================+
// | [>] verify_json                                              ( function ) |
// +---------------------------------------------------------------------------+
static void verify_json(peer& connection, const json& source) {
  for (auto count : {size_t{0}, size_t{1}, size_t{50}, size_t{129}, size_t{137},
                     size_t{999}, size_t{1}}) {
    for (int m : {0, 7, -3}) {
      auto path = "/json/" + std::to_string(count) + "?m=" + std::to_string(m);
      // Check ordered mixed-size, mixed-encoding replies on one connection.
      connection.send("GET " + path +
                      " HTTP/1.1\r\nHost: local\r\n"
                      "Accept-Encoding: gzip, br\r\n\r\n" +
                      request(path));
      check_json(response(connection, true), source, count, m, true);
      check_json(response(connection, true), source, count, m, false);
    }
  }
  for (auto encoding :
       {"gzip;q=0", "*;q=0, identity;q=1", "gzip;q=0.1, identity;q=1"}) {
    connection.send(
        "GET /json/5?m=2 HTTP/1.1\r\nHost: local\r\n"
        "Accept-Encoding: " +
        std::string(encoding) + "\r\n\r\n");
    check_json(response(connection, true), source, 5, 2, false);
  }
  connection.send(
      "GET /json/1 HTTP/1.1\r\nHost: local\r\n"
      "Accept-Encoding: gzip;q=0, identity;q=0\r\n\r\n");
  require(response(connection, true).status == 406,
          "JSON accepted forbidden encodings");
  connection.send(request("/json/1?m=invalid"));
  require(response(connection, true).status == 400,
          "JSON accepted invalid multiplier");
  if (!source.items().empty()) {
    connection.send(request("/json/1?m=9223372036854775807"));
    require(response(connection, true).status == 400,
            "JSON total overflow was accepted");
  }
  connection.send(request("/json/1?m=1"));
  check_json(response(connection, true), source, 1, 1, false);
}
#endif

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] main                                                  ( entry-point ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
int main(int argc, char** argv) {
  return guarded([&] {
    require(argc == 3 || (argc == 4 && std::string(argv[3]) == "--plain"),
            "Expected HttpArena executable, metadata and optional --plain");
    static_assert(clock::is_steady);
    require(std::chrono::duration<double>(clock::duration(1)).count() <= .0001,
            "A monotonic high-resolution clock is required");
    auto metadata = json::load(argv[2]);
    require(metadata["completeness"]["middleware"].boolean(),
            "The driver must expose doba's middleware-capable HTTP API");
    require(metadata["spec"].items().size() == 1 &&
                metadata["spec"].items().front().string() == "h1" &&
                metadata["resilience"].boolean(),
            "HttpArena quality suites are not enabled");
    std::set<std::string> names;
    for (const auto& name : metadata["tests"].items()) {
      names.insert(name.string());
    }
    // Framework HTTP/1.1 scored set, audited against HttpArena's catalog at
    // 5a160e93418e47a1902e4bdf42763e478209ac1a (2026-12-07).
    const std::set<std::string> scored{"baseline",
                                       "limited-conn",
                                       "async",
                                       "latency-10k",
                                       "latency-1m",
                                       "connections-1m",
                                       "connections-1m-tls",
                                       "json-comp",
                                       "json-tls",
                                       "8gbit"};
    require(
        std::includes(names.begin(), names.end(), scored.begin(), scored.end()),
        "HttpArena driver is missing a scored HTTP/1.1 profile");
    require(names.size() == metadata["tests"].items().size(),
            "Duplicate HttpArena profile");
    require(
        names == std::set<std::string>{"baseline", "pipelined", "limited-conn",
                                       "async", "latency-10k", "latency-1m",
                                       "connections-1m", "connections-1m-tls",
                                       "json-comp", "json-tls", "8gbit",
                                       "static-tls"},
        "HttpArena profile inventory changed");
    for (auto key : {"WORKERS", "PORT"}) {
      for (auto value : std::string(key) == "WORKERS"
                            ? std::vector<std::string>{"0", "-1", "x"}
                            : std::vector<std::string>{"0", "65536", "x"}) {
        process::environment environment{{"WORKERS", "1"}, {"PORT", "8080"}};
        environment[key] = value;
        auto result = run({argv[1]}, 5s, environment);
        clean_diagnostics(result.errors);
        require(
            result.code == 1 && result.errors.find(key) != std::string::npos,
            "Invalid driver environment was accepted");
      }
    }
    auto exercise = [&](int workers, bool automatic, bool empty = false) {
      temporary_directory directory;
      auto folder = directory.path();
#ifdef DOBA_TOOL_LIBDEFLATE
      const auto dataset = empty ? json(json::array{}) : json_dataset();
      write_json(folder / "dataset.json", dataset);
#else
      (void)empty;
      write(folder / "dataset.json", "[]");
#endif
      fs::create_directory(folder / "static");
      std::string static_body(17003, '\0');
      for (size_t i = 0; i < static_body.size(); ++i)
        static_body[i] = static_cast<char>(i % 251);
      write(folder / "static/probe.bin", static_body);
      if (argc == 3) {
#ifdef DOBA_TOOL_TLS
        certificate(folder);
#else
        throw std::runtime_error("TLS verifier support is required");
#endif
      }
      auto port = peer::available_port();
      auto tls_port = peer::available_port();
      while (tls_port == port) tls_port = peer::available_port();
      process::environment environment{
          {"PORT", std::to_string(port)},
          {"TLS_PORT", std::to_string(tls_port)},
          {"DATASET_PATH", (folder / "dataset.json").string()},
          {"STATIC_DIR", (folder / "static").string()},
          {"TLS_CERT", (folder / "server.crt").string()},
          {"TLS_KEY", (folder / "server.key").string()}};
      if (!automatic) environment["WORKERS"] = std::to_string(workers);
      process child({argv[1]}, environment,
                    automatic ? std::vector<std::string>{"WORKERS"}
                              : std::vector<std::string>{});
      auto deadline = clock::now() + 10s;
      for (;;) {
        require(!child.poll(), "Driver exited: " + child.errors());
        try {
          peer probe(port);
          break;
        } catch (const std::exception&) {
          require(clock::now() < deadline, "Driver startup timeout");
          std::this_thread::sleep_for(20ms);
        }
      }
      verify(port);
      verify_spec(port);
      verify_held(port, tls_port,
                  argc == 3 ? folder / "server.crt" : fs::path{});
#ifdef DOBA_TOOL_LIBDEFLATE
      {
        peer connection(port);
        verify_json(connection, dataset);
        peer secure(tls_port);
        secure.tls(folder / "server.crt", TLS1_3_VERSION, "http/1.1");
        verify_json(secure, dataset);
        secure.send(request("/static/probe.bin") +
                    request("/static/missing.bin") +
                    request("/static/probe.bin"));
        expect_response(secure, 200, static_body, true);
        require(response(secure, true).status == 404,
                "Missing static file was accepted");
        expect_response(secure, 200, static_body, true);
        secure.send(post("/echo", static_body, true));
        expect_response(secure, 200, static_body, true);
      }
      std::vector<std::future<void>> json_clients;
      for (int i = 0; i < 8; ++i) {
        json_clients.push_back(std::async(std::launch::async, [&, i] {
          peer connection(port);
          const auto count = static_cast<size_t>(i % 2 ? 137 : 1);
          connection.send("GET /json/" + std::to_string(count) +
                          "?m=5 HTTP/1.1\r\nHost: local\r\n"
                          "Accept-Encoding: gzip\r\n\r\n");
          check_json(response(connection, true), dataset, count, 5, true);
        }));
      }
      for (auto& client : json_clients) client.get();
#endif
      require(!child.poll(), "Driver exited during validation");
      child.stop(5s);
      require(child.errors().find(
                  "workers per listener: " + std::to_string(workers) + ';') !=
                  std::string::npos,
              "Effective driver worker count differs: " + child.errors());
    };
    exercise(1, false);
#ifdef DOBA_TOOL_LIBDEFLATE
    exercise(1, false, true);
#endif
#ifdef __linux__
    cpu_set_t original, limited;
    CPU_ZERO(&limited);
    require(sched_getaffinity(0, sizeof(original), &original) == 0,
            "Cannot read test CPU affinity");
    int count = 0;
    for (int index = 0; index < CPU_SETSIZE && count < 2; ++index) {
      if (CPU_ISSET(index, &original)) {
        CPU_SET(index, &limited);
        ++count;
      }
    }
    require(count > 0 && sched_setaffinity(0, sizeof(limited), &limited) == 0,
            "Cannot limit driver affinity");
    try {
      exercise(count, true);
    } catch (...) {
      sched_setaffinity(0, sizeof(original), &original);
      throw;
    }
    require(sched_setaffinity(0, sizeof(original), &original) == 0,
            "Cannot restore test CPU affinity");
#endif
    std::cout
        << "HttpArena scored inventory, baseline, pipeline, dynamic async "
           "and held connections: PASS\n";
#ifdef DOBA_TOOL_LIBDEFLATE
    std::cout << "JSON fields, extensions, gzip, TLS, buffer reuse and "
                 "concurrency: PASS\n";
#endif
  });
}
