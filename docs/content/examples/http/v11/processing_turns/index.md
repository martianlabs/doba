# Keep deferred work moving

<a name="concurrent-http-processing-turns"></a>

What happens when a handler isn't ready to reply yet? Let's give one HTTP engine three requests and supply the turns it needs to finish them. You'll run everything in memory, so you can focus on the handoff.

If you're building a transport, try [the synchronous in-memory tutorial](../../../../extend/transports.md) first. This example adds the processing loop that the simpler transport leaves out.

<!-- tutorial-run -->

## Check the result

You should see:

```text
Concurrent handlers: 3; ordered output: 1 2 3
```

All three handlers begin waiting before any response is emitted. Their replies still come out in request order.

## Follow the loop

Open the complete source linked above. **on_bytes_received** starts work and returns a **processing_result**. The loop checks whether the engine wants an immediate turn, a deadline, or a turn after output drains. It then calls **on_processing_turn** until no more work is requested.

This adapter captures output immediately, so it can report that output is drained. Its **sleep_until** is just how this standalone program waits for a deadline. An application executor isn't part of the engine interface.

The example also overwrites the original receive string after delivery. The engine must keep what it needs rather than relying on borrowed input staying around.

## Make it yours

Change the handler's one-millisecond wait to ten milliseconds, rebuild and run again. The program should still report **ordered output: 1 2 3**. The wait changes when work becomes ready, not the response order.

You've finished the transport path. Use the [verification checklist](../../../../extend/verification.md) to check the rest of your adapter's responsibilities. For network examples, [TCP async routes](../async_routes/index.md) and [HTTPS](../https_hello_world/index.md) use the native workers to provide turns. The [engine reference](../../../../reference/protocol/http/v11/engine.md) has the exact contracts.
