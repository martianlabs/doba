<a name="middleware"></a>
<h1>
  <a href="../../resources/docs/guide/h1-middleware.svg#gh-light-mode-only">
    <img src="../../resources/docs/guide/h1-middleware.svg" alt="Middleware">
  </a>
  <a href="../../resources/docs/guide/h1-middleware-dark.svg#gh-dark-mode-only">
    <img src="../../resources/docs/guide/h1-middleware-dark.svg" alt="Middleware">
  </a>
</h1>

Need a header on every response? Want to reject a request before it reaches your
handler? Put that work in middleware. Call `next()` to carry on, or return a
response straight away.

Start with a route, then share a chain across the app when you need it. The types
and their order are chosen at compile time; each instance holds its settings.

<a name="start-with-one-route"></a>
<h2>
  <a href="../../resources/docs/guide/h2-start-with-one-route.svg#gh-light-mode-only">
    <img src="../../resources/docs/guide/h2-start-with-one-route.svg" alt="Start with one route">
  </a>
  <a href="../../resources/docs/guide/h2-start-with-one-route-dark.svg#gh-dark-mode-only">
    <img src="../../resources/docs/guide/h2-start-with-one-route-dark.svg" alt="Start with one route">
  </a>
</h2>

With `http_server.h` included, these aliases keep the examples short:

```cpp
using namespace martianlabs::doba;
using protocol::http::middleware_chain;
using protocol::http::v11::request;
using protocol::http::v11::response;
```

Here is a middleware that adds a header after the handler runs:

```cpp
struct response_header {
  std::string name;
  std::string value;

  template<typename Next>
  void operator()(const request&, response& res, Next next) const {
    next();
    res.set_header(name, value);
  }
};
```

Pass a chain as the last argument when registering a route:

```cpp
http_server<> app({.worker_count = 1, .ip = "127.0.0.1", .port = "8080"});
app.add_route("GET", "/hello",
    [](const request&, response& res) {
      res.ok_200().set_body("hello");
    },
    middleware_chain{response_header{"X-Application", "doba"}});
```

Start the server as usual. `/hello` now returns `hello` with an
`X-Application: doba` header. Add more instances to the chain in entry order:
`middleware_chain{first, second}` runs first, second, handler, then unwinds second,
first. The after code runs before the response is sent.

<a name="share-it-across-the-app"></a>
<h2>
  <a href="../../resources/docs/guide/h2-share-it-across-the-app.svg#gh-light-mode-only">
    <img src="../../resources/docs/guide/h2-share-it-across-the-app.svg" alt="Share it across the app">
  </a>
  <a href="../../resources/docs/guide/h2-share-it-across-the-app-dark.svg#gh-dark-mode-only">
    <img src="../../resources/docs/guide/h2-share-it-across-the-app-dark.svg" alt="Share it across the app">
  </a>
</h2>

Put the global chain in the router type and pass its settings to the server:

```cpp
using chain = middleware_chain<response_header>;
using routes = protocol::http::router<request, response, chain>;
using application = http_server<request, response, routes>;

application app(
    {.worker_count = 1, .ip = "127.0.0.1", .port = "8080"}, {},
    chain{response_header{"X-Application", "doba"}});
```

Register your routes as usual. The global chain wraps route middleware,
authentication and the handler, including generated 404/405 responses. Malformed
requests rejected by the decoder and interim responses stay outside the chain.
`https_server` accepts the same setup with [TLS settings](04-transports-and-tls.md).

<a name="stop-a-request-early"></a>
<h2>
  <a href="../../resources/docs/guide/h2-stop-a-request-early.svg#gh-light-mode-only">
    <img src="../../resources/docs/guide/h2-stop-a-request-early.svg" alt="Stop a request early">
  </a>
  <a href="../../resources/docs/guide/h2-stop-a-request-early-dark.svg#gh-dark-mode-only">
    <img src="../../resources/docs/guide/h2-stop-a-request-early-dark.svg" alt="Stop a request early">
  </a>
</h2>

Skip `next()` when you already have the response:

```cpp
struct require_client_id {
  template<typename Next>
  void operator()(const request& req, response& res, Next next) const {
    if (!req.exist_header("X-Client-Id")) {
      res.bad_request_400().set_body("missing X-Client-Id");
      return;
    }
    next();
  }
};
```

The rest of the chain and the handler are skipped. Middleware already waiting
for `next()` still gets control back. Call `next()` at most once.

<a name="going-async"></a>
<h2>
  <a href="../../resources/docs/guide/h2-going-async.svg#gh-light-mode-only">
    <img src="../../resources/docs/guide/h2-going-async.svg" alt="Going async">
  </a>
  <a href="../../resources/docs/guide/h2-going-async-dark.svg#gh-dark-mode-only">
    <img src="../../resources/docs/guide/h2-going-async-dark.svg" alt="Going async">
  </a>
</h2>

Return `common::task<>` and use `co_await next()` when the work can suspend:

```cpp
struct response_header_async {
  template<typename Next>
  common::task<> operator()(const request&, response& res, Next next) const {
    co_await next();
    res.set_header("X-Application", "doba");
  }
};
```

Register it just like the synchronous version. Keep every middleware in a chain
in the same mode:

| Chain | Handler it can wrap |
| --- | --- |
| Synchronous | Synchronous |
| Asynchronous | Synchronous or asynchronous |

An async route also needs an async global chain, if you have one. An async global
chain puts every decoded request on the async path, so choose the synchronous
version when nothing needs to suspend.

<a name="a-few-ground-rules"></a>
<h2>
  <a href="../../resources/docs/guide/h2-a-few-ground-rules.svg#gh-light-mode-only">
    <img src="../../resources/docs/guide/h2-a-few-ground-rules.svg" alt="A few ground rules">
  </a>
  <a href="../../resources/docs/guide/h2-a-few-ground-rules-dark.svg#gh-dark-mode-only">
    <img src="../../resources/docs/guide/h2-a-few-ground-rules-dark.svg" alt="A few ground rules">
  </a>
</h2>

- Take `Next` by value, as above. Use it during the call, on the same thread;
  always await the async version.
- Register middleware before starting the server. Instances serve concurrent
  requests, so keep per-request state in local variables.
- Code after `next()` may be skipped on an exception or disconnect. Use RAII
  for cleanup that must happen either way.

Ready to try it? The [runnable example](../../examples/http/v11/middleware/README.md)
includes both modes. The [reference](../reference/protocol/http/common/middleware_chain.md)
covers controllers, authentication, errors and ownership. Back to the
[guide index](README.md).
