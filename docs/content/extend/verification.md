# Verify the boundary.

Got your protocol or transport working? Nice. Before giving it real traffic, let's check what happens when messages arrive in pieces, output gets delayed or a connection closes halfway through. C++ concepts check the methods; these checks cover how your implementation behaves.

## Input lifetime and fragmentation

- Feed fresh immutable input for one connection at a time.
- Fragment messages at different byte boundaries and combine several messages
  into one receive. Retain incomplete messages in engine-owned storage.
- Reuse input storage after the call returns to expose accidental borrowed references.
- Treat `processing_result` as future work, not a partial-consumption count.

## Output and ownership

- Specify when head/body views are captured and when their storage may be reused.
- Transfer source reader ownership explicitly. Keep borrowed backing storage
  valid until the reader is released.
- For bundled TCP, test the terminal-reader rule, empty submissions, hard
  output caps and later-output rejection. These are TCP runtime guarantees,
  not guarantees inferred from the concept alone.
- Exercise partial sends, failures and cleanup of queued output.

## Processing and concurrency

- Serialize input, processing and engine destruction per connection.
- Invoke send/close callbacks during the current engine turn and on that
  calling thread. Never schedule an escaped callback on another executor.
- Verify immediate, monotonic-deadline and output-drained interests used by
  the engine. Do not silently drop requested work.
- Test multiple connections and concurrent factory invocation. Serialization
  does not imply thread affinity.

## Closure and lifecycle

- Specify graceful close versus abort and the fate of accepted output.
- Exercise start failure, stop during pending output, repeated stop, and restart
  where supported.
- Keep lifecycle administration outside worker callbacks. Respect the wrapper's
  non-reentrant lifecycle hooks.
- Check notification balance and resource release on failure as well as success.

## Limits and evidence

Test malformed input, maximum message sizes, slow peers, source and allocation
failures, and cancellation paths appropriate to your implementation.
Measure the exact combination under representative load and record compiler,
platform, configuration and source revision.

Consult the [engine contract](../reference/protocol/contracts.md),
[processing contract](../reference/protocol/processing_result.md),
[transport contract](../reference/transport/contracts.md),
[TCP runtime contract](../reference/transport/tcp.md#runtime-contract) and
[TLS contract](../reference/transport/tls.md) for bundled guarantees.
