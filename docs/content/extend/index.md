# Extension is the model.

Protocols and transports are independent extension points in doba. Use the
included implementations, replace either side, or supply both through the
generic [server](../reference/server.md). HTTP/1.1 is one implementation of this model.

## Bring a protocol

The [protocol walkthrough](protocols.md) builds a line-based echo engine over TCP.
It covers retained input, callbacks, processing results, factory construction
and a runnable server with no HTTP routing.

## Bring a transport

The [transport walkthrough](transports.md) keeps the included HTTP/1.1 engine
and replaces socket delivery with an in-memory transport. It covers engine
creation, callbacks, output capture and the limits of a synchronous demo.

## Verify the runtime boundary

Concepts establish the required C++ shape. The [verification guide](verification.md)
covers the ownership, concurrency, lifecycle and resource guarantees that must
also hold at runtime.

## Keep the boundary safe


The examples are small on purpose. When you move beyond them, keep three
runtime rules from the [contracts](../learn/core-model.md#protocol-contract) in
view:

- **Input.** Deliver fresh immutable RX bytes for one connection at a time.
  The engine retains incomplete messages; the transport reuses its RX buffer.
- **Output.** Copy accepted head/body bytes before send returns and take ownership
  of the optional reader. Its backing storage must remain valid until release.
  One reader is terminal; later nonempty output or another reader is rejected.
  Empty sends without a reader are no-ops and consume no TX budget.
- **Threads and close.** The engine invokes send/close only inside its current
  input or processing turn, on that calling thread. Registered callbacks must not escape for
  delayed or cross-thread invocation. Close ends new input and drains accepted
  output; errors and output-limit violations may abort it. Administration belongs
  to a sequential external owner outside worker callbacks.

The [TCP runtime contract](../reference/transport/tcp.md#runtime-contract)
specifies buffers, reader lifetime, platform limits and stop behavior. A C++
concept checks signatures; implementing it alone does not prove these guarantees.

For implementation-specific request and response storage, read
[HTTP customization](../protocols/customization.md).
