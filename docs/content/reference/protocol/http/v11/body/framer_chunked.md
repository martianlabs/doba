<a id="framer-chunked"></a>

# framer_chunked



**Header:** [include/protocol/http/v11/body/framer_chunked.h](../../../../../../../include/protocol/http/v11/body/framer_chunked.h)

Validates a chunked Transfer-Encoding body.

### protocol::http::v11::body

[framer_chunked](#type-framer-chunked)

### protocol::http::v11::body::framer_chunked

[kDefaultMaxChunkExtensionSize](#constant-kdefaultmaxchunkextensionsize) ·
[kDefaultMaxTrailerSectionSize](#constant-kdefaultmaxtrailersectionsize) ·
[consume](#method-consume)

<a id="api"></a>

## API



<a id="type-framer-chunked"></a>

## framer_chunked

**TYPE** · *protocol::http::v11::body*

**Declaration synopsis:**

```cpp
class framer_chunked { ... };
```

Validates a chunked Transfer-Encoding body.

**Source:** [include/protocol/http/v11/body/framer_chunked.h](../../../../../../../include/protocol/http/v11/body/framer_chunked.h)

<a id="constant-kdefaultmaxchunkextensionsize"></a>

## kDefaultMaxChunkExtensionSize

**CONSTANT** · *protocol::http::v11::body::framer_chunked*

```cpp
static constexpr std::size_t kDefaultMaxChunkExtensionSize =
      policies::kDefaultMaxChunkExtensionSize;
```

Defines the default max chunk extension size constant.

**Value:** `policies::kDefaultMaxChunkExtensionSize`

**Source:** [include/protocol/http/v11/body/framer_chunked.h](../../../../../../../include/protocol/http/v11/body/framer_chunked.h)

<a id="constant-kdefaultmaxtrailersectionsize"></a>

## kDefaultMaxTrailerSectionSize

**CONSTANT** · *protocol::http::v11::body::framer_chunked*

```cpp
static constexpr std::size_t kDefaultMaxTrailerSectionSize =
      policies::kDefaultMaxTrailerSectionSize;
```

Defines the default max trailer section size constant.

**Value:** `policies::kDefaultMaxTrailerSectionSize`

**Source:** [include/protocol/http/v11/body/framer_chunked.h](../../../../../../../include/protocol/http/v11/body/framer_chunked.h)

<a id="method-consume"></a>

## consume

**METHOD** · *protocol::http::v11::body::framer_chunked*

```cpp
framer_state consume(std::span<const std::byte> input);
```

Validates the chunked framing in input. Returns bytes consumed and whether the body is complete (last-chunk + terminating CRLF seen).

**Parameters:**

- **input:** Input data to process. Declaration: `std::span<const std::byte> input`.

**Returns:** A `framer_state` describing progress, completion, and errors.

**Source:** [include/protocol/http/v11/body/framer_chunked.h](../../../../../../../include/protocol/http/v11/body/framer_chunked.h)
