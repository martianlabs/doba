# Build a server. Choose your pieces.

Start with the model, then choose a working implementation. doba composes
protocol engines and transports through C++20 contracts.

## Understand the model

The [core model](core-model.md) explains what the generic server owns, what a
protocol engine does, and where a transport takes over. Start here to
understand how the pieces can change independently.

## Use the included implementations

Build [your first HTTP/1.1 server](getting-started.md) with one route over TCP.
Then explore [HTTP/1.1](../protocols/http-1-1.md),
[middleware](../protocols/middleware.md), and
[TCP and optional TLS](../transports/tcp-and-tls.md).
This is a convenient first server, not a requirement to use HTTP.

## Bring your own

Build a [protocol engine](../extend/protocols.md) for a line-based TCP server,
or keep an included engine and [implement a transport](../extend/transports.md).
Both paths include runnable examples and runtime rules that concepts cannot check.

## Prepare to operate

Read [limits and operation](limits-and-operation.md) before deploying.
Match guarantees to their implementation and verify custom integrations with
the [extension checklist](../extend/verification.md).

Consult the [reference](../reference/index.md) for signatures, defaults and
ownership. Read [performance and quality](../performance/index.md) for evidence.
