<a name="examples"></a>

# Examples


## Compose your own server

Start with a [custom protocol](protocol/custom_protocol/index.md) over TCP,
or keep an included engine and try a [custom transport](transport/custom_transport/index.md).
Use [TLS echo](protocol/tls_echo/index.md) for a custom protocol with encryption.
The [extension walkthroughs](../extend/index.md) explain the contracts.

## Use the included HTTP engine

Build [hello_world](http/v11/hello_world/index.md), then try
[routes](http/v11/static_routes/index.md), [request bodies](http/v11/request_body_text/index.md),
and [responses](http/v11/response_body_values/index.md).
The [HTTP/1.1 catalogue](http/v11/index.md) continues by task.

Configure and build the project from the repository root before running an
executable:

```text
cmake -S . -B out/build/release -DCMAKE_BUILD_TYPE=Release
cmake --build out/build/release
```

Use `http_server<>` for HTTP/1.1 over TCP. Optional TLS on Linux and Windows is demonstrated by
[HTTPS](http/v11/https_hello_world/index.md) and
[a custom TLS protocol](protocol/tls_echo/index.md). To change HTTP's
request, response, or router, follow the
[custom request](http/v11/custom_http_request/index.md),
[custom response](http/v11/custom_http_response/index.md), and
[custom router](http/v11/custom_http_router/index.md) examples.

The generic `server<...>` joins an engine and a transport without HTTP routing.
The [custom protocol](protocol/custom_protocol/index.md) example pairs it
with TCP. The [custom transport](transport/custom_transport/index.md)
example keeps HTTP/1.1 and runs it in memory. Explore these after the HTTP
examples if you need to replace either side.

[Common utilities](common/index.md) has standalone examples to consult when
you need their APIs.


Network examples use TCP or the separate TCP-based TLS class on
Linux and Windows. Neither transport supplies an application executor. The
[processing-turn example](http/v11/processing_turns/index.md) demonstrates
concurrent handlers through the single HTTP engine using an in-memory adapter.
Linux and Windows TCP supply these turns natively; see
[async_routes](http/v11/async_routes/index.md). For global and per-route
composition, see [middleware](http/v11/middleware/index.md). TLS forwards them too; the
[HTTPS example](http/v11/https_hello_world/index.md) includes an async route.
A separate executor is not part of the engine interface.

See the [TCP runtime contract](../reference/transport/tcp.md#runtime-contract)
and [policy reference](../reference/transport/tcp_policies.md) for
callback lifetime, a terminal prefix/source reader, hard limits and stop behavior.
