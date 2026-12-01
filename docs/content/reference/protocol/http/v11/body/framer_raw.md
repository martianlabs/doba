<a id="framer-raw"></a>

# framer_raw



**Header:** [include/protocol/http/v11/body/framer_raw.h](../../../../../../../include/protocol/http/v11/body/framer_raw.h)

Detects the Content-Length-framed body boundary within an already-wire- encoded input buffer.

### protocol::http::v11::body

[framer_raw](#type-framer-raw)

### protocol::http::v11::body::framer_raw

[consume](#method-consume)

<a id="api"></a>

## API



<a id="type-framer-raw"></a>

## framer_raw

**TYPE** · *protocol::http::v11::body*

**Declaration synopsis:**

```cpp
class framer_raw { ... };
```

Detects the Content-Length-framed body boundary within an already-wire- encoded input buffer.

**Source:** [include/protocol/http/v11/body/framer_raw.h](../../../../../../../include/protocol/http/v11/body/framer_raw.h)

<a id="method-consume"></a>

## consume

**METHOD** · *protocol::http::v11::body::framer_raw*

```cpp
framer_state consume(std::span<const std::byte> input);
```

Consumes up to (expected_ - accumulated_) bytes from input. Returns immediately with complete=true when Content-Length is reached. A zero Content-Length body completes on the first call with consumed=0.

**Parameters:**

- **input:** Input data to process. Declaration: `std::span<const std::byte> input`.

**Returns:** A `framer_state` describing progress, completion, and errors.

**Source:** [include/protocol/http/v11/body/framer_raw.h](../../../../../../../include/protocol/http/v11/body/framer_raw.h)
