<a id="writer-chunked"></a>

# writer_chunked



**Header:** [include/protocol/http/v11/body/writer_chunked.h](../../../../../../../include/protocol/http/v11/body/writer_chunked.h)

Encodes an outgoing chunked Transfer-Encoding body. Each call to write() wraps the caller-supplied raw payload into a single chunk: <hex-size>\r\n<payload>\r\n A zero-length payload is skipped (it would otherwise be mistaken for the terminating chunk). Call end() once, after the last write(), to emit the terminating "0\r\n\r\n" sequence (no

### protocol::http::v11::body

[writer_chunked](#type-writer-chunked)

### protocol::http::v11::body::writer_chunked

[write(payload, dst)](#method-write) ·
[write(payload, dst)](#method-write-2) ·
[end](#method-end)

<a id="api"></a>

## API



<a id="type-writer-chunked"></a>

## writer_chunked

**TYPE** · *protocol::http::v11::body*

**Declaration synopsis:**

```cpp
class writer_chunked { ... };
```

Encodes an outgoing chunked Transfer-Encoding body. Each call to write() wraps the caller-supplied raw payload into a single chunk: <hex-size>\r\n<payload>\r\n A zero-length payload is skipped (it would otherwise be mistaken for the terminating chunk). Call end() once, after the last write(), to emit the terminating "0\r\n\r\n" sequence (no

**Source:** [include/protocol/http/v11/body/writer_chunked.h](../../../../../../../include/protocol/http/v11/body/writer_chunked.h)

<a id="method-write"></a>

## write

**METHOD** · *protocol::http::v11::body::writer_chunked*

```cpp
bool write(std::span<const std::byte> payload, common::writer& dst);
```

Encodes payload as a single chunk and writes it into dst.

**Parameters:**

- **payload:** Payload bytes to process or send. Declaration: `std::span<const std::byte> payload`.
- **dst:** Destination for the result. Declaration: `common::writer& dst`.

**Returns:** A boolean result; see the operation description for its meaning.

**Source:** [include/protocol/http/v11/body/writer_chunked.h](../../../../../../../include/protocol/http/v11/body/writer_chunked.h)

<a id="method-write-2"></a>

## write

**METHOD** · *protocol::http::v11::body::writer_chunked*

```cpp
bool write(std::string_view payload, common::writer& dst);
```

Writes data.

**Parameters:**

- **payload:** Payload bytes to process or send. Declaration: `std::string_view payload`.
- **dst:** Destination for the result. Declaration: `common::writer& dst`.

**Returns:** A boolean result; see the operation description for its meaning.

**Source:** [include/protocol/http/v11/body/writer_chunked.h](../../../../../../../include/protocol/http/v11/body/writer_chunked.h)

<a id="method-end"></a>

## end

**METHOD** · *protocol::http::v11::body::writer_chunked*

```cpp
bool end(common::writer& dst);
```

Emits the terminating chunk (no trailers). Idempotent: subsequent calls are no-ops.

**Parameters:**

- **dst:** Destination for the result. Declaration: `common::writer& dst`.

**Returns:** A boolean result; see the operation description for its meaning.

**Source:** [include/protocol/http/v11/body/writer_chunked.h](../../../../../../../include/protocol/http/v11/body/writer_chunked.h)
