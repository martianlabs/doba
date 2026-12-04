# Make the server your own

Have a protocol in mind? A different way to deliver bytes? doba lets you bring either piece, or both. The included HTTP engine and TCP/TLS transports use the same extension model.

## Start with a protocol

[Build a line-based echo server](protocols.md). You'll receive bytes, keep an unfinished line, and send a reply over TCP. Then [give it TLS](../examples/protocol/tls_echo/index.md). No HTTP knowledge needed.

## Start with a transport

[Run an engine entirely in memory](transports.md). You'll feed it a request and capture its reply without opening a socket. Then [supply processing turns](../examples/http/v11/processing_turns/index.md) for handlers that need to wait.

Both paths use Git, CMake 3.20+ and a C++20 compiler. The transport path also assumes you're comfortable with templates and callbacks. Each tutorial includes the build and run steps.

## When your experiment becomes an integration

Use the [verification checklist](verification.md) to check ownership, concurrency, closure and limits. C++ concepts check the required methods; your implementation still has to keep its runtime promises.

Keep the [protocol contract](../reference/protocol/contracts.md) or [transport contract](../reference/transport/contracts.md) nearby when you need an exact signature. If you only want to change an HTTP request, response or router, follow [HTTP customization](../protocols/customization.md).
