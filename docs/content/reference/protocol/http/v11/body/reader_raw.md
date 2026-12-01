<a id="reader-raw"></a>

# reader_raw



**Header:** [include/protocol/http/v11/body/reader_raw.h](../../../../../../../include/protocol/http/v11/body/reader_raw.h)

Decodes a Content-Length-framed body by pulling wire bytes from a common::reader source and filling the caller-supplied output span.

### protocol::http::v11::body

[reader_raw](#type-reader-raw)

### protocol::http::v11::body::reader_raw

[read](#method-read) ·
[take_view](#method-take-view)

<a id="api"></a>

## API



<a id="type-reader-raw"></a>

## reader_raw

**TYPE** · *protocol::http::v11::body*

**Declaration synopsis:**

```cpp
class reader_raw { ... };
```

Decodes a Content-Length-framed body by pulling wire bytes from a common::reader source and filling the caller-supplied output span.

**Source:** [include/protocol/http/v11/body/reader_raw.h](../../../../../../../include/protocol/http/v11/body/reader_raw.h)

<a id="method-read"></a>

## read

**METHOD** · *protocol::http::v11::body::reader_raw*

```cpp
reader_state read(common::reader& src, std::span<std::byte> output);
```

Pulls up to (expected_ - accumulated_) bytes from src into output. Returns immediately with complete=true when Content-Length is reached. A zero Content-Length body completes on the first call with produced=0.

**Parameters:**

- **src:** Source reader or byte range. Declaration: `common::reader& src`.
- **output:** Destination or output callback, as specified by its type. Declaration: `std::span<std::byte> output`.

**Returns:** A `reader_state` describing progress, completion, and errors.

**Source:** [include/protocol/http/v11/body/reader_raw.h](../../../../../../../include/protocol/http/v11/body/reader_raw.h)

<a id="method-take-view"></a>

## take_view

**METHOD** · *protocol::http::v11::body::reader_raw*

```cpp
std::optional<std::span<const std::byte>> take_view(
      std::span<const std::byte> source, std::size_t maximum);
```

Takes the current non-owning byte view.

**Parameters:**

- **source:** Source data or object to read from. Declaration: `std::span<const std::byte> source`.
- **maximum:** Maximum allowed size or count. Declaration: `std::size_t maximum`.

**Returns:** A `std::optional<std::span<const std::byte>>` containing the result when present; otherwise `std::nullopt`.

**Source:** [include/protocol/http/v11/body/reader_raw.h](../../../../../../../include/protocol/http/v11/body/reader_raw.h)
