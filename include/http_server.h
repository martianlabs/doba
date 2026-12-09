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

#ifndef martianlabs_doba_http_server_h
#define martianlabs_doba_http_server_h

#include <mutex>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <utility>

#include "common/date_server.h"
#include "contracts.h"
#include "protocol/http/common/auth/contracts.h"
#include "protocol/http/common/router.h"
#include "protocol/http/v11/contracts.h"
#include "protocol/http/v11/engine.h"
#include "protocol/http/v11/request.h"
#include "protocol/http/v11/response.h"
#include "server.h"
#include "transport/tcp.h"

namespace martianlabs::doba {
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] http_server                                                 ( class ) |
// +---------------------------------------------------------------------------+
// | Composes a TCP HTTP/1.1 routing with a protocol engine and transport.     |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
template <typename RQty = protocol::http::v11::request,
          typename RSty = protocol::http::v11::response,
          typename ROty = protocol::http::router<RQty, RSty>,
          protocol::contracts::engine ENty =
              protocol::http::v11::engine<RQty, RSty, ROty>,
          template <typename, typename> class TRty = transport::tcp,
          typename... AUty>
  requires contracts::http_server<RQty, RSty, ROty, ENty, TRty> &&
           (protocol::http::auth::contracts::provider<AUty, RQty> && ...)
class http_server
    : public server<
          ENty,
          TRty<ENty, protocol::http::v11::detail::engine_factory<ENty, ROty>>> {
 public:
  // +=========================================================================+
  // | [>] CONSTRUCTORs/DESTRUCTORs                                 ( public ) |
  // +-------------------------------------------------------------------------+
  template <typename Chain>
    requires(sizeof...(AUty) == 0 && std::constructible_from<ROty, Chain>)
  http_server(typename TRty<ENty, protocol::http::v11::detail::engine_factory<
                                      ENty, ROty>>::policies_type
                  transport_configuration,
              typename ENty::policies_type engine_configuration,
              Chain middleware)
      : http_server(std::move(transport_configuration),
                    std::move(engine_configuration), std::tuple<>{},
                    std::move(middleware)) {}

  explicit http_server(
      typename TRty<ENty,
                    protocol::http::v11::detail::engine_factory<ENty, ROty>>::
          policies_type transport_configuration = {},
      typename ENty::policies_type engine_configuration = {})
    requires(sizeof...(AUty) == 0)
      : http_server(std::move(transport_configuration),
                    std::move(engine_configuration), std::tuple<>{}) {}

  template <typename... RouterArgs>
  explicit http_server(
      typename TRty<ENty,
                    protocol::http::v11::detail::engine_factory<ENty, ROty>>::
          policies_type transport_configuration,
      typename ENty::policies_type engine_configuration,
      std::tuple<AUty...> authentication, RouterArgs&&... router_args)
      : server<ENty,
               TRty<ENty,
                    protocol::http::v11::detail::engine_factory<ENty, ROty>>>{
            std::move(transport_configuration),
            protocol::http::v11::detail::make_engine_factory<ENty>(
                std::move(engine_configuration), this->router_)},
        authentication_(std::move(authentication)),
        router_(std::forward<RouterArgs>(router_args)...) {
    // +-----------------------------------------------------------------------+
    // | Let's set 'on_starting' callback that will be used to start the date  |
    // | server when the HTTP server starts.                                   |
    // +-----------------------------------------------------------------------+
    this->set_on_starting([this]() {
      {
        std::lock_guard<std::mutex> lock(registration_mutex_);
        registration_closed_ = true;
      }
      common::date_server::get().start();
    });
    // +-----------------------------------------------------------------------+
    // | Let's set 'on_start_failed' callback that will be used to stop the    |
    // | date server when the HTTP server fails to start.                      |
    // +-----------------------------------------------------------------------+
    this->set_on_start_failed([this]() {
      common::date_server::get().stop();
      std::lock_guard<std::mutex> lock(registration_mutex_);
      registration_closed_ = false;
    });
    // +-----------------------------------------------------------------------+
    // | Let's set 'on_stopped' callback that will be used to stop the date    |
    // | server when the HTTP server stops.                                    |
    // +-----------------------------------------------------------------------+
    this->set_on_stopped([this]() {
      common::date_server::get().stop();
      std::lock_guard<std::mutex> lock(registration_mutex_);
      registration_closed_ = false;
    });
  }
  ~http_server() { this->stop(); }
  // +=========================================================================+
  // | [>] add_route                                                ( public ) |
  // +-------------------------------------------------------------------------+
  template <typename Hty, typename... Mty>
    requires protocol::http::detail::router_handler_lambda<Hty>
  http_server& add_route(std::string_view method, std::string_view route,
                         Hty handler,
                         protocol::http::middleware_chain<Mty...> middleware) {
    std::lock_guard<std::mutex> lock(registration_mutex_);
    if (registration_closed_)
      throw std::runtime_error("Cannot add route when the server is running");
    router_.add(method, route, std::move(handler), std::move(middleware));
    return *this;
  }

  // +=========================================================================+
  // | [>] add_route                                                ( public ) |
  // +-------------------------------------------------------------------------+
  template <typename Aty, typename Hty, typename... Mty>
    requires protocol::http::detail::router_handler_lambda<Hty> &&
             (std::same_as<Aty, AUty> || ...)
  http_server& add_route(std::string_view method, std::string_view route,
                         Hty handler,
                         protocol::http::middleware_chain<Mty...> middleware) {
    static_assert(
        (std::size_t{0} + ... + std::size_t{std::same_as<Aty, AUty>}) == 1,
        "An authentication provider type must be unique");
    std::lock_guard<std::mutex> lock(registration_mutex_);
    if (registration_closed_)
      throw std::runtime_error("Cannot add route when the server is running");
    const auto& provider = std::get<Aty>(authentication_);
    router_.add(
        method, route, std::move(handler), std::move(middleware),
        [&provider](const RQty& req) { return provider.authenticate(req); });
    return *this;
  }
  // +=========================================================================+
  // | [>] add_route                                                ( public ) |
  // +-------------------------------------------------------------------------+
  // | Adds a route to the server's router.                                    |
  // +-------------------------------------------------------------------------+
  template <typename Hty>
    requires protocol::http::detail::router_handler_lambda<Hty>
  http_server& add_route(std::string_view method, std::string_view route,
                         Hty handler) {
    std::lock_guard<std::mutex> lock(registration_mutex_);
    if (registration_closed_) {
      throw std::runtime_error("Cannot add route when the server is running");
    }
    this->router_.add(method, route, std::move(handler));
    return *this;
  }
  // +=========================================================================+
  // | [>] add_route                                                ( public ) |
  // +-------------------------------------------------------------------------+
  template <typename Aty, typename Hty>
    requires protocol::http::detail::router_handler_lambda<Hty> &&
             (std::same_as<Aty, AUty> || ...)
  http_server& add_route(std::string_view method, std::string_view route,
                         Hty handler) {
    static_assert(
        (std::size_t{0} + ... + std::size_t{std::same_as<Aty, AUty>}) == 1,
        "An authentication provider type must be unique");
    std::lock_guard<std::mutex> lock(registration_mutex_);
    if (registration_closed_) {
      throw std::runtime_error("Cannot add route when the server is running");
    }
    const auto& provider = std::get<Aty>(authentication_);
    this->router_.add(method, route, std::move(handler),
                      [&provider](const RQty& request) {
                        return provider.authenticate(request);
                      });
    return *this;
  }
  // +=========================================================================+
  // | [>] add_controller                                           ( public ) |
  // +-------------------------------------------------------------------------+
  // | Adds a controller to the server's router.                               |
  // +-------------------------------------------------------------------------+
  template <typename CTty, typename... Args>
  http_server& add_controller(Args&&... args) {
    std::lock_guard<std::mutex> lock(registration_mutex_);
    if (registration_closed_) {
      throw std::runtime_error(
          "Cannot add controller when the server is running");
    }
    this->router_.template add_controller<CTty>(std::forward<Args>(args)...);
    return *this;
  }

 private:
  // +=========================================================================+
  // | [>] ATTRIBUTEs                                              ( private ) |
  // +-------------------------------------------------------------------------+
  std::tuple<AUty...> authentication_;
  ROty router_;
  std::mutex registration_mutex_;
  bool registration_closed_{false};
};
}  // namespace martianlabs::doba

#endif
