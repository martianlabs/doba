<a id="framer-state"></a>

# framer_state



**Header:** [include/protocol/http/v11/body/framer_state.h](../../../../../../../include/protocol/http/v11/body/framer_state.h)

Result of a body framer consume() call. consumed  - bytes taken from the input span (wire bytes, including any chunked framing). Caller advances its buffer by this amount; the remainder belongs to the next request. complete  - body fully parsed; no further consume() calls needed. has_error - a protocol or size-limit error was detected. error     -

### protocol::http::v11::body

[framer_state](#type-framer-state)

### protocol::http::v11::body::framer_state

[consumed](#field-consumed) ·
[complete](#field-complete) ·
[has_error](#field-has-error) ·
[error](#field-error)

<a id="api"></a>

## API



<a id="type-framer-state"></a>

## framer_state

**TYPE** · *protocol::http::v11::body*

**Declaration synopsis:**

```cpp
struct framer_state { ... };
```

Result of a body framer consume() call. consumed  - bytes taken from the input span (wire bytes, including any chunked framing). Caller advances its buffer by this amount; the remainder belongs to the next request. complete  - body fully parsed; no further consume() calls needed. has_error - a protocol or size-limit error was detected. error     -

**Source:** [include/protocol/http/v11/body/framer_state.h](../../../../../../../include/protocol/http/v11/body/framer_state.h)

<a id="field-consumed"></a>

## consumed

**FIELD** · *protocol::http::v11::body::framer_state*

```cpp
std::size_t consumed = 0;
```

Consumed bytes from the input span (wire bytes, including framing).

**Value:** `0`

**Source:** [include/protocol/http/v11/body/framer_state.h](../../../../../../../include/protocol/http/v11/body/framer_state.h)

<a id="field-complete"></a>

## complete

**FIELD** · *protocol::http::v11::body::framer_state*

```cpp
bool complete = false;
```

Body fully parsed; no further consume() calls needed.

**Value:** `false`

**Source:** [include/protocol/http/v11/body/framer_state.h](../../../../../../../include/protocol/http/v11/body/framer_state.h)

<a id="field-has-error"></a>

## has_error

**FIELD** · *protocol::http::v11::body::framer_state*

```cpp
bool has_error = false;
```

A protocol or size-limit error was detected.

**Value:** `false`

**Source:** [include/protocol/http/v11/body/framer_state.h](../../../../../../../include/protocol/http/v11/body/framer_state.h)

<a id="field-error"></a>

## error

**FIELD** · *protocol::http::v11::body::framer_state*

```cpp
framer_error error = framer_error::none;
```

Error code, if has_error is true.

**Value:** `framer_error::none`

**Source:** [include/protocol/http/v11/body/framer_state.h](../../../../../../../include/protocol/http/v11/body/framer_state.h)
