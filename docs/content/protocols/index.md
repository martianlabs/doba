# Define the conversation.

A protocol engine decides what incoming bytes mean and what a server sends
back. It does not need to own a socket. The generic server composes an engine
with a transport through the [protocol contracts](../reference/protocol/contracts.md).

## Included: HTTP/1.1

The included [HTTP/1.1 engine](http-1-1.md) provides parsing, responses,
routing, body readers and writers, and synchronous or cooperative asynchronous
handlers. [Middleware](middleware.md) composes behavior globally or per route.

[http_server](../reference/http_server.md) pairs that engine with TCP by default.
[https_server](../reference/https_server.md) uses the optional TLS transport.
HTTP request, response and routing contracts belong to this implementation.
A custom non-HTTP engine does not have to implement them.

See [HTTP customization](customization.md) for request and response storage
contracts specific to the included engine.

## Yours: a protocol engine

Implement the engine concept, supply a factory, and compose it with a suitable
transport through [server](../reference/server.md).
The [protocol walkthrough](../extend/protocols.md) builds a line-based echo
engine over TCP. The [TLS echo example](../examples/protocol/tls_echo/index.md)
uses a custom protocol over TLS.

## The shared boundary

Each engine provides policies, callback registration, an input operation,
and a processing-turn operation. Both entry points return
[processing_result](../reference/protocol/processing_result.md). It describes
future work, not partial consumption of the borrowed input block.

Read the [core model](../learn/core-model.md) and the selected transport's
runtime contract for serialization, output capture and closure. Compile-time
conformance checks shape, not runtime correctness.
