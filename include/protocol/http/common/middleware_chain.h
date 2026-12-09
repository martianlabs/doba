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

#ifndef martianlabs_doba_protocol_http_middleware_chain_h
#define martianlabs_doba_protocol_http_middleware_chain_h

#include <concepts>
#include <functional>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

#include "common/task.h"

namespace martianlabs::doba::protocol::http {
namespace detail {
// Used only to inspect the declared result, never to execute middleware.
// +===========================================================================+
// | [>] middleware_probe                                           ( struct ) |
// +---------------------------------------------------------------------------+
struct middleware_probe {
  common::task<void> operator()() const;
};
// +===========================================================================+
// | [>] middleware_owns_next                                       ( struct ) |
// +---------------------------------------------------------------------------+
template <typename>
struct middleware_owns_next : std::false_type {};
// +===========================================================================+
// | [>] middleware_owns_next                                       ( struct ) |
// +---------------------------------------------------------------------------+
template <typename C, typename R, typename Q, typename S, typename Next>
struct middleware_owns_next<R (C::*)(Q, S, Next) const>
    : std::bool_constant<!std::is_reference_v<Next>> {};
// +===========================================================================+
// | [>] middleware_owns_next                                       ( struct ) |
// +---------------------------------------------------------------------------+
template <typename C, typename R, typename Q, typename S, typename Next>
struct middleware_owns_next<R (C::*)(Q, S, Next) const noexcept>
    : std::bool_constant<!std::is_reference_v<Next>> {};
}  // namespace detail

// Immutable configuration shared by requests. Middleware must be
// const-callable; mutable application state referenced by it must support
// concurrent access.
// +===========================================================================+
// | [>] middleware_chain                                            ( class ) |
// +---------------------------------------------------------------------------+
template <typename... Mty>
class middleware_chain {
 public:
  // +=========================================================================+
  // | [>] CONSTANTs                                                ( public ) |
  // +-------------------------------------------------------------------------+
  static constexpr bool empty = sizeof...(Mty) == 0;

  // +=========================================================================+
  // | [>] CONSTRUCTORs/DESTRUCTORs                                 ( public ) |
  // +-------------------------------------------------------------------------+
  middleware_chain()
    requires(std::default_initializable<Mty> && ...)
  = default;
  explicit middleware_chain(Mty... middleware)
    requires(!empty)
      : middleware_(std::move(middleware)...) {}

  // +=========================================================================+
  // | [>] asynchronous                                             ( public ) |
  // +-------------------------------------------------------------------------+
  template <typename Q, typename S>
  static constexpr bool asynchronous =
      (std::same_as<std::invoke_result_t<const Mty&, const Q&, S&,
                                         detail::middleware_probe>,
                    common::task<void>> ||
       ...);

  // +=========================================================================+
  // | [>] invoke                                                   ( public ) |
  // +-------------------------------------------------------------------------+
  template <typename Q, typename S, typename Terminal>
  void invoke(const Q& req, S& res, Terminal terminal) const {
    static_assert((std::same_as<std::invoke_result_t<const Mty&, const Q&, S&,
                                                     detail::middleware_probe>,
                                void> &&
                   ...),
                  "Synchronous middleware must return void");
    invoke_sync<0>(req, res, terminal);
  }

  // Own the terminal callable in this frame: a temporary coroutine lambda must
  // not disappear while its operator() is suspended.
  // +=========================================================================+
  // | [>] invoke_async                                             ( public ) |
  // +-------------------------------------------------------------------------+
  template <typename Q, typename S, typename Terminal>
  common::task<void> invoke_async(const Q& req, S& res,
                                  Terminal terminal) const {
    static_assert((std::same_as<std::invoke_result_t<const Mty&, const Q&, S&,
                                                     detail::middleware_probe>,
                                common::task<void>> &&
                   ...),
                  "Asynchronous middleware must return task<void>");
    co_await invoke_async_at<0>(req, res, terminal);
  }

 private:
  // +=========================================================================+
  // | [>] next_step                                                ( struct ) |
  // +-------------------------------------------------------------------------+
  template <std::size_t I, typename Q, typename S, typename Terminal,
            bool Async>
  struct next_step {
    // +=======================================================================+
    // | [>] ATTRIBUTEs                                             ( public ) |
    // +-----------------------------------------------------------------------+
    const middleware_chain& chain;
    const Q& req;
    S& res;
    Terminal& terminal;
    mutable bool called{false};

    // +=======================================================================+
    // | [>] CONSTRUCTORs/DESTRUCTORs                               ( public ) |
    // +-----------------------------------------------------------------------+
    next_step(const next_step&) = delete;
    next_step(next_step&& other) noexcept
        : chain(other.chain),
          req(other.req),
          res(other.res),
          terminal(other.terminal),
          called(std::exchange(other.called, true)) {}
    next_step(const middleware_chain& c, const Q& q, S& s, Terminal& t)
        : chain(c), req(q), res(s), terminal(t) {
      using middleware = std::tuple_element_t<I - 1, std::tuple<Mty...>>;
      static_assert(
          detail::middleware_owns_next<
              decltype(&middleware::template operator()<next_step>)>::value,
          "Middleware must take its continuation by value");
    }

    // +=======================================================================+
    // | [>] operator()                                             ( public ) |
    // +-----------------------------------------------------------------------+
    auto operator()() const {
      if (std::exchange(called, true)) {
        throw std::logic_error("Middleware continuation already invoked");
      }
      if constexpr (Async)
        return chain.template invoke_async_at<I>(req, res, terminal);
      else
        chain.template invoke_sync<I>(req, res, terminal);
    }
  };

  // +=========================================================================+
  // | [>] invoke_sync                                             ( private ) |
  // +-------------------------------------------------------------------------+
  template <std::size_t I, typename Q, typename S, typename Terminal>
  void invoke_sync(const Q& req, S& res, Terminal& terminal) const {
    if constexpr (I == sizeof...(Mty)) {
      std::invoke(terminal);
    } else {
      std::invoke(
          std::get<I>(middleware_), req, res,
          next_step<I + 1, Q, S, Terminal, false>{*this, req, res, terminal});
    }
  }

  // +=========================================================================+
  // | [>] invoke_async_at                                         ( private ) |
  // +-------------------------------------------------------------------------+
  template <std::size_t I, typename Q, typename S, typename Terminal>
  common::task<void> invoke_async_at(const Q& req, S& res,
                                     Terminal& terminal) const {
    if constexpr (I == sizeof...(Mty)) {
      if constexpr (std::same_as<std::invoke_result_t<Terminal&>,
                                 common::task<void>>)
        return std::invoke(terminal);
      else
        return invoke_sync_terminal(terminal);
    } else {
      // The continuation itself lives in the middleware's coroutine frame.
      return std::invoke(
          std::get<I>(middleware_), req, res,
          next_step<I + 1, Q, S, Terminal, true>{*this, req, res, terminal});
    }
  }

  // +=========================================================================+
  // | [>] invoke_sync_terminal                                    ( private ) |
  // +-------------------------------------------------------------------------+
  template <typename Terminal>
  static common::task<void> invoke_sync_terminal(Terminal& terminal) {
    std::invoke(terminal);
    co_return;
  }

#ifdef _MSC_VER
  [[msvc::no_unique_address]]
#else
  [[no_unique_address]]
#endif
  // +=========================================================================+
  // | [>] ATTRIBUTEs                                              ( private ) |
  // +-------------------------------------------------------------------------+
  std::tuple<Mty...> middleware_;
};

template <typename... Mty>
middleware_chain(Mty...) -> middleware_chain<Mty...>;
}  // namespace martianlabs::doba::protocol::http

#endif
