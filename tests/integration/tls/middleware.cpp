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

#include "../../helpers/tool_peer.h"
#include "../../helpers/tool_response.h"
#include "https_server.h"

namespace {
using namespace martianlabs::doba;
using namespace protocol::http;
using protocol::http::v11::request;
using protocol::http::v11::response;
// +===========================================================================+
// | [>] tls_header                                                 ( struct ) |
// +---------------------------------------------------------------------------+
struct tls_header {
  unsigned& entered;
  template <typename Next>
  common::task<> operator()(const request&, response& res, Next next) const {
    ++entered;
    co_await common::yield();
    co_await next();
    res.set_header("X-Middleware", "tls");
  }
};
}  // namespace

// +===========================================================================+
// | [>] main                                                  ( entry-point ) |
// +---------------------------------------------------------------------------+
int main(int argc, char** argv) {
  using namespace martianlabs::doba;
  using namespace protocol::http;
  using namespace martianlabs::doba::tests::tools;
  return guarded([&] {
    require(argc == 3, "Expected certificate and key");
    const auto port = peer::available_port();
    transport::tls_policies configuration;
    configuration.worker_count = 1;
    configuration.ip = "127.0.0.1";
    configuration.port = std::to_string(port);
    configuration.certificate_file = argv[1];
    configuration.private_key_file = argv[2];
    using Q = protocol::http::v11::request;
    using S = protocol::http::v11::response;
    using chain = middleware_chain<tls_header>;
    using routes = router<Q, S, chain>;
    unsigned entered = 0, handled = 0;
    https_server<Q, S, routes> app(configuration, {},
                                   chain{tls_header{entered}});
    app.add_route("GET", "/x/:id", [&](const Q&, S& res, int id) {
      ++handled;
      res.ok_200().set_body(id);
    });
    app.start();
    peer client(port);
    client.tls(argv[1], TLS1_3_VERSION, "http/1.1");
    client.send(tests::tools::request("/x/42"));
    const auto result = tests::tools::response(client);
    require(result.status == 200 && result.body == "42",
            "TLS middleware response mismatch");
    require(result.headers.at("x-middleware") == "tls",
            "TLS middleware did not finish");
    require(entered == 1 && handled == 1,
            "TLS middleware invocation count changed");
    client.send(tests::tools::request("/missing"));
    const auto missing = tests::tools::response(client);
    require(
        missing.status == 404 && missing.headers.at("x-middleware") == "tls",
        "TLS middleware did not wrap route miss");
    require(missing.body.empty() && entered == 2 && handled == 1,
            "TLS middleware route miss dispatched or ran twice");
    app.stop();
    require(client.receive(1).empty(), "TLS middleware stop retained output");
  });
}
