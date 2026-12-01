<a id="results"></a>

# results



**Header:** [include/protocol/http/v11/results.h](../../../../../../include/protocol/http/v11/results.h)

HTTP/1.1 decoding result for the selected request and response types.

### protocol::http::v11

[deserialization_result](#type-deserialization-result) ·
[serialization_result](#type-serialization-result)

### protocol::http::v11::deserialization_result

[code](#field-code) ·
[request](#field-request) ·
[response](#field-response)

### protocol::http::v11::serialization_result

[head](#field-head) ·
[body](#field-body) ·
[source](#field-source)

<a id="api"></a>

## API



<a id="type-deserialization-result"></a>

## deserialization_result

**TYPE** · *protocol::http::v11*

**Declaration synopsis:**

```cpp
template <typename RQty, typename RSty>
struct deserialization_result { ... };
```

HTTP/1.1 decoding result for the selected request and response types.

**Template parameters:**

- **RQty:** `typename RQty`.
- **RSty:** `typename RSty`.

**Source:** [include/protocol/http/v11/results.h](../../../../../../include/protocol/http/v11/results.h)

<a id="field-code"></a>

## code

**FIELD** · *protocol::http::v11::deserialization_result*

```cpp
deserialization_status code = deserialization_status::kInvalidSource;
```

Stores the code value.

**Value:** `deserialization_status::kInvalidSource`

**Source:** [include/protocol/http/v11/results.h](../../../../../../include/protocol/http/v11/results.h)

<a id="field-request"></a>

## request

**FIELD** · *protocol::http::v11::deserialization_result*

```cpp
std::optional<RQty> request;
```

Stores the request value.

**Value:** No explicit initializer appears in this declaration.

**Source:** [include/protocol/http/v11/results.h](../../../../../../include/protocol/http/v11/results.h)

<a id="field-response"></a>

## response

**FIELD** · *protocol::http::v11::deserialization_result*

```cpp
std::optional<RSty> response;
```

Stores the response value.

**Value:** No explicit initializer appears in this declaration.

**Source:** [include/protocol/http/v11/results.h](../../../../../../include/protocol/http/v11/results.h)

<a id="type-serialization-result"></a>

## serialization_result

**TYPE** · *protocol::http::v11*

**Declaration synopsis:**

```cpp
struct serialization_result { ... };
```

Borrows head and body bytes and owns an optional source. The transport copies both views before the call returns.

**Source:** [include/protocol/http/v11/results.h](../../../../../../include/protocol/http/v11/results.h)

<a id="field-head"></a>

## head

**FIELD** · *protocol::http::v11::serialization_result*

```cpp
std::string_view head;
```

Stores the head value.

**Value:** No explicit initializer appears in this declaration.

**Source:** [include/protocol/http/v11/results.h](../../../../../../include/protocol/http/v11/results.h)

<a id="field-body"></a>

## body

**FIELD** · *protocol::http::v11::serialization_result*

```cpp
std::string_view body;
```

Stores the body value.

**Value:** No explicit initializer appears in this declaration.

**Source:** [include/protocol/http/v11/results.h](../../../../../../include/protocol/http/v11/results.h)

<a id="field-source"></a>

## source

**FIELD** · *protocol::http::v11::serialization_result*

```cpp
std::unique_ptr<common::reader> source;
```

Stores the source value.

**Value:** No explicit initializer appears in this declaration.

**Source:** [include/protocol/http/v11/results.h](../../../../../../include/protocol/http/v11/results.h)
