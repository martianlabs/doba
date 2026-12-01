<a id="framer-error"></a>

# framer_error



**Header:** [include/protocol/http/v11/body/framer_error.h](../../../../../../../include/protocol/http/v11/body/framer_error.h)

This header declares the types and operations listed below.

### protocol::http::v11::body

[framer_error](#enum-framer-error)

<a id="api"></a>

## API



<a id="enum-framer-error"></a>

## framer_error

**ENUM** · *protocol::http::v11::body*

```cpp
enum class framer_error : std::uint8_t {
  none,
  invalid_chunk_size,
  chunk_size_overflow,
  invalid_chunk_crlf,
  invalid_trailer,
  chunked_incomplete,
  raw_size_limit_exceeded,
  chunk_extension_size_limit_exceeded,
  trailer_size_limit_exceeded,
  chunked_size_limit_exceeded
};
```

Error codes shared by framer_raw and framer_chunked.

**Values:**

- **none:** None. Declaration: `none`.
- **invalid_chunk_size:** Invalid chunk size. Declaration: `invalid_chunk_size`.
- **chunk_size_overflow:** Chunk size overflow. Declaration: `chunk_size_overflow`.
- **invalid_chunk_crlf:** Invalid chunk crlf. Declaration: `invalid_chunk_crlf`.
- **invalid_trailer:** Invalid trailer. Declaration: `invalid_trailer`.
- **chunked_incomplete:** Chunked incomplete. Declaration: `chunked_incomplete`.
- **raw_size_limit_exceeded:** Raw size limit exceeded. Declaration: `raw_size_limit_exceeded`.
- **chunk_extension_size_limit_exceeded:** Chunk extension size limit exceeded. Declaration: `chunk_extension_size_limit_exceeded`.
- **trailer_size_limit_exceeded:** Trailer size limit exceeded. Declaration: `trailer_size_limit_exceeded`.
- **chunked_size_limit_exceeded:** Chunked size limit exceeded. Declaration: `chunked_size_limit_exceeded`.

**Source:** [include/protocol/http/v11/body/framer_error.h](../../../../../../../include/protocol/http/v11/body/framer_error.h)
