<a name="middleware-chain"></a>
<h1>
  <a href="../../../../../resources/docs/reference/protocol/http/common/middleware_chain/h1-middleware-chain.svg#gh-light-mode-only">
    <img src="../../../../../resources/docs/reference/protocol/http/common/middleware_chain/h1-middleware-chain.svg" alt="Middleware chain">
  </a>
  <a href="../../../../../resources/docs/reference/protocol/http/common/middleware_chain/h1-middleware-chain-dark.svg#gh-dark-mode-only">
    <img src="../../../../../resources/docs/reference/protocol/http/common/middleware_chain/h1-middleware-chain-dark.svg" alt="Middleware chain">
  </a>
</h1>

Header: [`protocol/http/common/middleware_chain.h`](../../../../../include/protocol/http/common/middleware_chain.h).
Namespace: `martianlabs::doba::protocol::http`.

```cpp
template<typename... Mty>
class middleware_chain;
```

An ordered, statically typed tuple of middleware instances. Types and order are
fixed at compilation; configuration values are supplied to the constructor.
Class template argument deduction supports `middleware_chain{first, second}`.
An empty `middleware_chain<>` is the router default and preserves direct handler
execution. No runtime middleware registry is used.

<a id="middleware-contract"></a>

## <a href="../../../../../resources/docs/reference/entry-accent.svg#gh-light-mode-only"><img src="../../../../../resources/docs/reference/entry-accent.svg" alt="" width="4" height="20"></a><a href="../../../../../resources/docs/reference/entry-accent-dark.svg#gh-dark-mode-only"><img src="../../../../../resources/docs/reference/entry-accent-dark.svg" alt="" width="4" height="20"></a> Middleware contract

Middleware has a const `operator()` templated on `Next`, takes
`(const request&, response&, Next)` and returns
either `void` or `common::task<void>`. `Next` is deduced with a template parameter:

```cpp
struct add_header {
  std::string value;
  template<typename Next>
  void operator()(const request&, response& res, Next next) const {
    next();
    res.set_header("X-Application", value);
  }
};
```

For asynchronous middleware, return `common::task<void>` and use
`co_await next()`. The continuation is passed by value, keeping it in the
coroutine frame while suspended. All middleware in a chain must use the same
execution model. A synchronous chain cannot wrap an asynchronous handler;
an asynchronous chain can wrap either handler type. A nonempty synchronous
global chain rejects asynchronous routes, including routes made asynchronous by
their own middleware. These errors are diagnosed during compilation.

`next` is move-only and can be called at most once. A second call throws
`std::logic_error`. Not calling it short-circuits the chain: prepare a response
and return. A continuation borrows its invocation; do not store it, run it on
another thread, return it, or use it after that invocation ends. An asynchronous
continuation must be awaited, not launched or discarded.
Taking `Next` by reference is rejected during compilation because a suspended
coroutine would otherwise retain a reference to a temporary continuation.

For `A, B`, the order is `A before, B before, handler, B after, A after`.
The after code runs before response serialization, not after network delivery.
Exceptions propagate through `next`, so middleware can catch downstream failures.
Uncaught exceptions use the engine's existing 500-and-close handling.
After code does not run automatically on exceptions or cancellation: use RAII
for mandatory cleanup. Disconnecting destroys the parent and suspended child
frames, including their local resources.

<a id="route-scope"></a>

## <a href="../../../../../resources/docs/reference/entry-accent.svg#gh-light-mode-only"><img src="../../../../../resources/docs/reference/entry-accent.svg" alt="" width="4" height="20"></a><a href="../../../../../resources/docs/reference/entry-accent-dark.svg#gh-dark-mode-only"><img src="../../../../../resources/docs/reference/entry-accent-dark.svg" alt="" width="4" height="20"></a> Route scope

```cpp
app.add_route("GET", "/hello", hello_handler,
              middleware_chain{add_header{"example"}});
```

The matching router overload is `add(method, path, handler, chain)`.
Controllers use `routes.add(method, path, member, chain)` inside
`register_routes`. Static, typed-parameter and wildcard routes are supported.
Existing overloads keep their behavior. Empty route chains preserve the original
handler without an extra wrapper.

With an authentication provider registered on the server, use
`app.add_route<Provider>(method, path, handler, chain)`. Middleware wraps
authentication: short-circuiting skips it, and after code can inspect a rejected
response. Authentication is evaluated once.

<a id="application-scope"></a>

## <a href="../../../../../resources/docs/reference/entry-accent.svg#gh-light-mode-only"><img src="../../../../../resources/docs/reference/entry-accent.svg" alt="" width="4" height="20"></a><a href="../../../../../resources/docs/reference/entry-accent-dark.svg#gh-dark-mode-only"><img src="../../../../../resources/docs/reference/entry-accent-dark.svg" alt="" width="4" height="20"></a> Application scope

```cpp
using chain = middleware_chain<add_header>;
using routes = router<request, response, chain>;
using application = http_server<request, response, routes>;

application app(transport_configuration, http_configuration,
                chain{add_header{"example"}});
```

`router<RQty, RSty, Chain>` owns the global chain and accepts its instance in
`explicit router(Chain)`. `middleware_type` names its type and
`middleware() const` returns a const reference. It need not be default
constructible when the middleware requires configuration.

For servers with authentication providers, the existing authentication tuple
remains third; the global chain is fourth:
`application(transport_configuration, http_configuration, authentication, chain)`.
`https_server` supports the same forms and preserves its HTTP/1.1 ALPN policy.

Execution order is global chain, route chain, authentication, handler. Global
middleware wraps generated 404/405 responses and other responses for decoded
requests. Decoder errors and interim responses are outside the pipeline. Global
asynchronous middleware makes all valid requests use asynchronous execution,
including synchronous handlers and route misses.

The engine still supports custom routers without `middleware_type`; those retain
their existing execution path. A custom router that exposes this opt-in must
also expose `middleware()` with the chain contract.

<a id="ownership-and-cost"></a>

## <a href="../../../../../resources/docs/reference/entry-accent.svg#gh-light-mode-only"><img src="../../../../../resources/docs/reference/entry-accent.svg" alt="" width="4" height="20"></a><a href="../../../../../resources/docs/reference/entry-accent-dark.svg#gh-dark-mode-only"><img src="../../../../../resources/docs/reference/entry-accent-dark.svg" alt="" width="4" height="20"></a> Ownership and cost

Global instances belong to the router; route instances belong to its stored
handler. They are shared by concurrent requests. Keep invocation state in local
variables; referenced services must outlive the server and support concurrency.
Route callbacks retain the router's existing copyable storage requirement.

The empty global chain has no additional storage or runtime selection. A
synchronous chain introduces no per-invocation allocation of its own. Route
composition remains inside the existing type-erased handler; inlining is a
compiler decision. Asynchronous composition uses coroutine frames, including
ownership of child tasks. It must not be presented as allocation-free.

See the [middleware guide](../../../../guide/07-middleware.md) and the
[compiled example](../../../../../examples/http/v11/middleware/README.md).
