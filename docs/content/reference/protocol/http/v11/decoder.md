<a id="decoder"></a>

# decoder



**Header:** [include/protocol/http/v11/decoder.h](../../../../../../include/protocol/http/v11/decoder.h)

Provides the http 1.1 decoder implementation.

### protocol::http::v11

[decoder](#type-decoder)

### protocol::http::v11::decoder

[deserialize](#method-deserialize) ·
[configuration](#method-configuration) ·
[make_response()](#method-make-response) ·
[make_response(head, body)](#method-make-response-2)

<a id="api"></a>

## API



<a id="type-decoder"></a>

## decoder

**TYPE** · *protocol::http::v11*

**Declaration synopsis:**

```cpp
template <contracts::request RQty, contracts::response RSty>
class decoder { ... };
```

Provides the http 1.1 decoder implementation.

**Template parameters:**

- **RQty:** `contracts::request RQty`.
- **RSty:** `contracts::response RSty`.

**Source:** [include/protocol/http/v11/decoder.h](../../../../../../include/protocol/http/v11/decoder.h)

<a id="method-deserialize"></a>

## deserialize

**METHOD** · *protocol::http::v11::decoder*

```cpp
deserialization_result<RQty, RSty> deserialize(std::string_view& input);
```

Consume one message, retaining only an unfinished message across calls.
The input view advances past the consumed bytes. Interim and rejection
responses returned in the result own their head and body storage; they do
not borrow output buffers from the engine or decoder.

**Parameters:**

- **input:** Input data to process. Declaration: `std::string_view& input`.

**Returns:** The decoding status, an optional completed request, and an
optional owned interim or rejection response in `deserialization_result<RQty, RSty>`.

**Source:** [include/protocol/http/v11/decoder.h](../../../../../../include/protocol/http/v11/decoder.h)

<a id="method-configuration"></a>

## configuration

**METHOD** · *protocol::http::v11::decoder*

```cpp
const policies& configuration() const noexcept;
```

Returns the decoder's configuration.

**Returns:** A value of type `const policies&`.

**Errors:** Declared `noexcept`.

**Source:** [include/protocol/http/v11/decoder.h](../../../../../../include/protocol/http/v11/decoder.h)

<a id="method-make-response"></a>

## make_response

**METHOD** · *protocol::http::v11::decoder*

```cpp
RSty make_response();
```

Creates a response that owns its bytes, with the configured limits.

**Returns:** A value of type `RSty`.

**Source:** [include/protocol/http/v11/decoder.h](../../../../../../include/protocol/http/v11/decoder.h)

<a id="method-make-response-2"></a>

## make_response

**METHOD** · *protocol::http::v11::decoder*

```cpp
RSty make_response(std::string& head, std::string& body);
```

Creates response.

**Parameters:**

- **head:** HTTP head data or its output buffer. Declaration: `std::string& head`.
- **body:** HTTP body data or its output buffer. Declaration: `std::string& body`.

**Returns:** A value of type `RSty`.

**Source:** [include/protocol/http/v11/decoder.h](../../../../../../include/protocol/http/v11/decoder.h)
