<a name="http-1-1"></a>

# HTTP/1.1

Ready to explore the included HTTP engine? This guide explains its building blocks. For a hands-on start, follow [the HTTP learning path](../learn/getting-started.md).
Register a route, read the request, and fill the response; doba handles the
HTTP/1.1 parsing and wire format around your handler.

<a name="routes"></a>
Routes pair an HTTP method with an absolute path. Register them before
*start*; doba rejects additions while the server is running.

<a name="static-routes"></a>

## Static routes

A static route matches one exact method and path. The handler receives a
read-only request and a response to fill. The
[static_routes example](../examples/http/v11/static_routes/index.md)
gives **GET**, **POST**, **PUT**, and **DELETE** their own handlers on
**/resources**. Its
[source](../../../examples/http/v11/static_routes/main.cpp) registers **GET**
like this:

```cpp
http_server.add_route(
    method_names::kGet, "/resources", [](const request&, response& res) {
      res.ok_200();
      res.add_header("Content-Type", "text/plain; charset=utf-8")
          .set_body("resource list");
      return;
    });
```

<a name="parametrized-routes"></a>

## Parametrized routes

A colon marks a path segment that becomes a typed handler argument. The
[parametrized_routes](../examples/http/v11/parametrized_routes/index.md)
example uses **/resources/:id/:detailed**. Its
[source](../../../examples/http/v11/parametrized_routes/main.cpp) declares the
types in the handler signature:

```cpp
http_server.add_route(
    method_names::kGet, "/resources/:id/:detailed",
    [](const request&, response& res, std::uint64_t id, bool detailed) {
      res.ok_200();
      std::string body = "resource " + std::to_string(id);
      if (detailed) body += " with details";
      res.add_header("Content-Type", "text/plain; charset=utf-8")
          .set_body(std::move(body));
      return;
    });
```

doba converts **id** to *std::uint64_t* and **detailed** to *bool* before the
handler runs. A failed conversion means the route does not match. The detail
flag accepts **true**, **false**, **1**, and **0**, ignoring case.

<a name="wildcard-routes"></a>

## Wildcard routes

A final **/\*** matches every path below that prefix. The
[wildcard_routes example](../examples/http/v11/wildcard_routes/index.md)
uses **/assets/\***, which matches **/assets/** and nested paths such as
**/assets/images/logo.svg**. It does not match **/assets**. The handler reads
the full path from the request; its
[source](../../../examples/http/v11/wildcard_routes/main.cpp) shows the route.
A wildcard must be the final segment and cannot share a route with typed
parameters.

When more than one pattern could match, doba checks static routes first,
then parametrized routes, then wildcard routes.

<a name="controllers"></a>

## Controllers

A controller groups route handlers around an instance that can keep state.
The [controllers example](../examples/http/v11/controllers/index.md)
creates two instances with different path prefixes. Each instance registers
an exact route and a parametrized route through *register_routes*; its
[source](../../../examples/http/v11/controllers/main.cpp) binds the handlers to
member functions:

```cpp
template <typename Rty>
void register_routes(Rty& routes) {
  routes.add(method_names::kGet, prefix_ + "/count",
             &counter_controller::count);
  routes.add(method_names::kGet, prefix_ + "/echo/:id",
             &counter_controller::echo);
}
```

The server creates the two instances before *start*:

```cpp
http_server.add_controller<counter_controller>("/first")
    .add_controller<counter_controller>("/second");
```

doba owns one instance per *add_controller* call, so **/first/count** and
**/second/count** keep separate counters. Requests to the same instance may
run concurrently; the example protects its counter with an atomic. The
registered routes use the same matching rules as routes added directly.

<a name="reading-requests"></a>

## Reading requests

The
[request_information](../examples/http/v11/request_information/index.md)
example reads the method,
absolute path, request-target form, host, and connection-close preference.
These accessors return views backed by the request, so use them while the
request is alive.

For values after the question mark, the
[query_parameters example](../examples/http/v11/query_parameters/index.md)
looks up **q** by name
and iterates every parsed pair. Named lookup returns an optional first match;
indexed access also exposes repeated names. For fields, the
[request_headers example](../examples/http/v11/request_headers/index.md)
shows case-insensitive name lookup and iteration. Check *exist_header* before
*get_header* when a field may be absent: the latter throws if it cannot find
the name.

<a name="request-bodies"></a>

## Request bodies

The engine receives a request only after its head and body are complete.
Synchronous requests borrow their field bytes and inline body directly from
the immutable transport buffer. A fragmented request uses the decoder's
residual storage until it is complete. Before invoking any asynchronous
handler, including one that completes immediately, the engine copies its
necessary field and inline body bytes into request-owned storage. This keeps
views saved by that handler valid across suspension. Bodies above the memory
threshold retain their file storage. Percent-encoded paths use separate
writable storage so the input buffer remains unchanged.
Synchronous responses borrow reusable head and inline-body strings owned by
the engine. Those strings start empty, grow on demand and retain their
capacity between responses. Asynchronous responses own separate storage.
`set_body(body::reader*)` copies the remaining payload; an inline raw reader
copies directly into response storage without an intermediate read buffer.
The writer and explicit source-reader overloads retain their streaming
behavior. The transport preserves output before `on_send` returns.

The body arrives through a reader. Check *has_body_reader* first, then call
*get_body_reader* and read until completion. The
[request_body_text example](../examples/http/v11/request_body_text/index.md)
echoes a POST body; its
[source](../../../examples/http/v11/request_body_text/main.cpp) uses this loop:

```cpp
std::array<std::byte, 1024> buffer{};
std::string text;
for (;;) {
  const auto state = req.get_body_reader()->read(buffer);
  if (state.has_error) {
    res.bad_request_400();
    res.set_body("unable to read request body");
    return;
  }
  text.append(reinterpret_cast<const char*>(buffer.data()), state.produced);
  if (state.complete) break;
}
```

*produced* is the valid byte count, *complete* ends the loop, and *has_error*
reports a read failure. The reader gives you decoded payload bytes whether
the request used **Content-Length** or chunked transfer coding. Need raw
bytes rather than text? The
[request_body_binary](../examples/http/v11/request_body_binary/index.md)
example reads the same way
without treating zero bytes as a terminator.

<a name="building-responses"></a>

## Building responses

Start with a status, then add fields and a body when that status permits one.
The
[response_statuses example](../examples/http/v11/response_statuses/index.md)
uses helpers for
**201 Created**, **307 Temporary Redirect**, and **204 No Content**. Its
[source](../../../examples/http/v11/response_statuses/main.cpp) sets a location
for the created resource:

```cpp
res.created_201();
res.add_header("Location", "/resources/1");
```

Use *add_header*, *set_header*, and *remove_header* to manage fields; the
[response_headers example](../examples/http/v11/response_headers/index.md)
shows all three. *set_body* accepts text, binary data with an explicit size,
or an arithmetic value in the
[response_body_values](../examples/http/v11/response_body_values/index.md)
example. For bodies built in parts, the
[response_body_writers](../examples/http/v11/response_body_writers/index.md)
example uses raw and chunked writers. Its
[source](../../../examples/http/v11/response_body_writers/main.cpp) shows both.
Finish a chunked writer with *end* before moving it into the response; doba
then emits the matching framing headers.

Some responses have special body rules. **204 No Content** has no body. The
[head_requests example](../examples/http/v11/head_requests/index.md)
registers one representation handler for **GET** and **HEAD**; doba keeps
the representation headers for **HEAD** but suppresses its message body.

<a name="async-routes"></a>

## Async routes

The single HTTP engine supports synchronous handlers and cooperative coroutine
handlers automatically. Several handlers on one connection can wait on their
own deadlines while later handlers advance; final responses remain in request
order. Only common::yield() and common::sleep_for() are supported managed
awaiters. There is no activation switch or injected application executor.

[processing_turns](../examples/http/v11/processing_turns/index.md) supplies
turns through an in-memory adapter. Plain Linux/Windows TCP transport workers
supply them directly; see
[async_routes](../examples/http/v11/async_routes/index.md).
TLS forwards these turns as well; see the
[HTTPS example](../examples/http/v11/https_hello_world/index.md).
See the [engine reference](../reference/protocol/http/v11/engine.md).

<a name="authentication"></a>

## Authentication

Keep health checks public and choose authentication for individual routes.
The [Basic example](../examples/http/v11/basic_auth/index.md) registers
a user/password validator; the
[Bearer example](../examples/http/v11/bearer_auth/index.md) registers
a token validator. Both include server setup and curl commands.

After listing the provider in the server's template arguments and supplying
its instance in the construction tuple, select it for each protected route:

```cpp
server.add_route("GET", "/health", [](const request&, response& res) {
  res.ok_200().set_body("ok");
});
server.add_route<auth::basic>("GET", "/private",
    [](const request&, response& res) {
      res.ok_200().set_body("Welcome");
    });
```

Doba interprets credentials; your validator decides whether to accept them.
Missing or rejected credentials produce **401** with a **WWW-Authenticate**
challenge, and the protected handler does not run. Malformed Bearer
credentials produce **400**. Existing public routes keep their behavior.

These examples use synchronous HTTP over TCP. Authentication checks run in
the engine after a complete request has been received. Protect credentials with the optional TLS transport
through `https_server<>`, or with a separate TLS termination layer.
The engine preserves response order, including rejections.

For the exact APIs, see [Basic](../reference/protocol/http/common/auth/basic.md),
[Bearer](../reference/protocol/http/common/auth/bearer.md), the
[provider contract](../reference/protocol/http/common/auth/contracts.md), and
[authentication results](../reference/protocol/http/common/auth/authentication_result.md).

That is the everyday HTTP path. Head back to the [guide index](../learn/index.md)
for TCP ownership, limits and the current TLS boundary.

<a name="middleware"></a>

## Middleware

Compose cross-cutting behavior with `protocol::http::middleware_chain`. Register
a chain on a route with `app.add_route(method, path, handler, chain)` or put its
type in `router<request, response, Chain>` for application scope. Types and order
are fixed at compilation; instances carry configuration. Existing routes use an
empty chain and keep direct execution.

Synchronous middleware calls `next()`; asynchronous middleware returns
`common::task<void>` and uses `co_await next()`. Skipping the continuation
short-circuits the request. Global middleware wraps route middleware,
authentication and the handler, including generated 404/405 responses.

Continue with the [middleware guide](middleware.md) for complete registration
examples and execution rules, or run the
[compiled example](../examples/http/v11/middleware/index.md).
The [reference](../reference/protocol/http/common/middleware_chain.md) covers
composition restrictions, ownership, concurrency and cancellation.
