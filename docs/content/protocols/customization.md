# Customize the HTTP implementation.

Want to give HTTP your own request, response or router? Try the [custom request](../examples/http/v11/custom_http_request/index.md), [custom response](../examples/http/v11/custom_http_response/index.md) or [custom router](../examples/http/v11/custom_http_router/index.md) tutorial first. Come back here when you need the storage and execution rules behind them.

These rules belong to the included HTTP engine. For a different wire format, [build your own protocol](../extend/protocols.md).

## Execution and processing

HTTP now reports immediate/deadline/output-drain needs through the returned
processing_result. The engine retains bounded unadmitted input itself and
supports several cooperative async handlers per connection, while preserving
response order. It has no input pause/resume hook, external execution service
or completion observer. All engine calls and destruction remain serialized.
See [the current engine contract](../reference/protocol/http/v11/engine.md).
Linux and Windows TCP supply serialized processing turns with monotonic
deadlines. TLS forwards the same results through its serialized adapter.
An in-memory adapter can also supply turns as shown by
[processing_turns](../examples/http/v11/processing_turns/index.md).

## Request storage

Custom HTTP requests accept a final `borrow_bytes` argument in `from(...)`.
The decoder supplies true so fields can reference its immutable input;
standalone factory calls default to owned field storage. Requests expose
`borrows_bytes()` and `make_owned()` for copying before async invocation.
`rebase_bytes(previous_address, current_buffer) noexcept` supports residual
relocation before dispatch; `body_is_stored()` and `body_wire_size()` determine
whether fragmented body bytes need residual storage. Borrowed input must
remain immutable; the standard request copies percent-encoded paths before
decoding them.
Their `begin_body(memory_threshold, declared_size)`,
`append_body(wire_bytes)` and
`finish_body(chunked, content_length, extension_limit, trailer_limit)`
operations support construction across receives; a false result reports a
storage failure. The decoder calls the factory once the head is complete,
but dispatches the request only after its body is complete. Deriving from the
built-in request supplies these operations.

## Response storage

Custom HTTP responses provide an owning factory
`from(max_head_size, body_memory_threshold)` and a synchronous factory
`from(max_head_size, body_memory_threshold, head_storage, body_storage)`.
The last two arguments are references to separate engine-owned `std::string`
objects. The synchronous response starts with fresh message state and writes
directly into them, reusing their capacity. These borrowed strings must outlive
serialization and the transport's output capture. The limits remain
operational bounds; no default capacity is reserved. Deriving from the
standard response supplies both storage modes. The custom response example
forwards both factories.


See [custom request](../examples/http/v11/custom_http_request/index.md),
[custom response](../examples/http/v11/custom_http_response/index.md), and
[custom router](../examples/http/v11/custom_http_router/index.md) for runnable examples.
