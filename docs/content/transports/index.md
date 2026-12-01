# Move the bytes. Keep the protocol.

A transport provides a connection and byte-delivery model. It creates engines,
wires send and close callbacks, delivers input, and manages connection lifetime.
The [transport concept](../reference/transport/contracts.md) defines the C++ shape;
each implementation also has a runtime contract.

## Included: TCP

The [TCP transport](../reference/transport/tcp.md) provides native Linux and
Windows backends. It serializes input and processing turns per connection,
captures submitted output and owns an accepted terminal source reader.

[TCP policies](../reference/transport/tcp_policies.md) configure the listener,
workers and resource limits. Read the
[runtime contract](../reference/transport/tcp.md#runtime-contract) before relying
on buffer, scheduling, shutdown or platform behavior.

## Included: TLS

The optional [TLS transport](../reference/transport/tls.md) reuses the native
TCP machinery with a serialized encryption adapter. Its application engine
receives decrypted bytes and keeps the same protocol boundary.

Enable `DOBA_ENABLE_TLS=ON`, provide OpenSSL 3.0 or newer, and link
`martianlabs::doba_tls`. Plain TCP consumers do not require OpenSSL.
Credentials, buffer budgets and shutdown limits are documented separately.

The [configuration walkthrough](tcp-and-tls.md) covers both included transports.

## Yours: a transport

Implement the contract and support the engine's runtime needs.
The [transport walkthrough](../extend/transports.md) runs the included HTTP/1.1
engine entirely in memory. It opens no listener.

A production transport needs deliberate ownership, concurrency, error handling,
scheduling and shutdown behavior. Use the [verification guide](../extend/verification.md)
to make those responsibilities explicit.
