# Let's build something.

New to doba? Pick what you want to make. Each path takes you from a running example to something you can change yourself. You can learn the plumbing along the way.

doba lets you pair a protocol engine with a transport. HTTP/1.1, TCP and TLS are included; your own implementations belong here too.

## Build an HTTP server

Start here if you want to get a server talking and explore the included HTTP engine. You'll need Git, CMake 3.20+, a C++20 compiler and curl. TLS only needs OpenSSL when you reach the last step.

1. [Get your first reply](getting-started.md) — build, run, say hello.
2. [Give each request a job](../examples/http/v11/static_routes/index.md) — route by method and path.
3. [Read what the client asks for](../examples/http/v11/query_parameters/index.md) — work with query parameters.
4. [Receive a message](../examples/http/v11/request_body_text/index.md) — read a request body.
5. [Choose your response](../examples/http/v11/response_body_values/index.md) — send text, bytes or numbers.
6. [Wrap a handler with middleware](../examples/http/v11/middleware/index.md) — share behavior between routes.
7. [Add TLS](../examples/http/v11/https_hello_world/index.md) — make the same kind of server speak HTTPS.

Each step runs a small example from the same checkout. They share a port, so stop one before starting the next. The **Next step** link keeps you on this path.

## Build your own protocol

Have a different conversation in mind? Start here. You only need basic C++ and the same build tools; you can skip the HTTP path.

1. [Teach the server a new conversation](../extend/protocols.md) — write a line-based echo engine and run it over TCP.
2. [Encrypt your protocol with TLS](../examples/protocol/tls_echo/index.md) — keep line framing in the engine and add encrypted delivery.

## Build your own transport

Want to control delivery? Start with a tiny in-memory transport. This path assumes you're comfortable with C++ templates and callbacks. The second step adds cooperative work.

1. [Run an engine without a socket](../extend/transports.md) — feed a request and capture its reply in memory.
2. [Keep deferred work moving](../examples/http/v11/processing_turns/index.md) — supply processing turns when a handler needs more time.

## Looking for something specific?

Pick a task from [all tutorials](../examples/index.md), or look up a type in the [API reference](../reference/index.md). The [core model](core-model.md) explains how the pieces fit together when you're curious.

Before putting a server to work, read [limits and operation](limits-and-operation.md). If you're building a protocol or transport, use the [verification checklist](../extend/verification.md) too.
