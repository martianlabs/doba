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

#include "http_server.h"
using namespace martianlabs::doba;
using namespace protocol::http;
using namespace protocol::http::v11;
// +===========================================================================+
// | [>] sync_middleware                                            ( struct ) |
// +---------------------------------------------------------------------------+
struct sync_middleware {
  template <typename Next>
  void operator()(const request&, response&, Next next) const {
    next();
  }
};
// +===========================================================================+
// | [>] async_middleware                                           ( struct ) |
// +---------------------------------------------------------------------------+
struct async_middleware {
  template <typename Next>
  common::task<> operator()(const request&, response&, Next next) const {
    co_await next();
  }
};
// +===========================================================================+
// | [>] invalid_middleware                                         ( struct ) |
// +---------------------------------------------------------------------------+
struct invalid_middleware {
  template <typename Next>
  int operator()(const request&, response&, Next) const {
    return 1;
  }
};
// +===========================================================================+
// | [>] borrowed_middleware                                        ( struct ) |
// +---------------------------------------------------------------------------+
struct borrowed_middleware {
  template <typename Next>
  common::task<> operator()(const request&, response&, const Next& next) const {
    co_await next();
  }
};
#ifndef DOBA_COMPILE_ALLOW
#define DOBA_COMPILE_ALLOW 0
#endif
// +===========================================================================+
// | [>] check                                                    ( function ) |
// +---------------------------------------------------------------------------+
void check() {
  auto sync = [](const request&, response&) {};
  auto async = [](const request&, response&) -> common::task<> { co_return; };
#if DOBA_COMPILE_CASE == 1
  router<request, response> routes;
  using component =
      std::conditional_t<DOBA_COMPILE_ALLOW, async_middleware, sync_middleware>;
  routes.add("GET", "/", async, middleware_chain{component{}});
#elif DOBA_COMPILE_CASE == 2
  using component =
      std::conditional_t<DOBA_COMPILE_ALLOW, async_middleware, sync_middleware>;
  router<request, response, middleware_chain<component> > routes;
  routes.add("GET", "/", async);
#elif DOBA_COMPILE_CASE == 3
  router<request, response> routes;
  using component =
      std::conditional_t<DOBA_COMPILE_ALLOW, async_middleware, sync_middleware>;
  routes.add("GET", "/", sync,
             middleware_chain{component{}, async_middleware{}});
#elif DOBA_COMPILE_CASE == 4
  router<request, response> routes;
  using component = std::conditional_t<DOBA_COMPILE_ALLOW, sync_middleware,
                                       invalid_middleware>;
  routes.add("GET", "/", sync, middleware_chain{component{}});
#elif DOBA_COMPILE_CASE == 5
  router<request, response> routes;
  using component = std::conditional_t<DOBA_COMPILE_ALLOW, async_middleware,
                                       borrowed_middleware>;
  routes.add("GET", "/", sync, middleware_chain{component{}});
#else
  router<request, response> routes;
  routes.add("GET", "/sync", sync, middleware_chain{sync_middleware{}});
  routes.add("GET", "/async", async, middleware_chain{async_middleware{}});
  routes.add("GET", "/promoted", sync, middleware_chain{async_middleware{}});
#endif
}
