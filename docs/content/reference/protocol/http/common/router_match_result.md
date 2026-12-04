<a id="router-match-result"></a>

# router_match_result



**Header:** [include/protocol/http/common/router_match_result.h](../../../../../../include/protocol/http/common/router_match_result.h)

Provides the router match result protocol component.

This result is part of the custom-router integration contract. Its handler
references borrow entries owned by the router; keep those entries valid while
the engine uses a match. The *detail* handler types in these fields are
implementation adapters, not supported handler-construction APIs. Register
handlers through *router::add*; a custom router can delegate to a public router,
as shown in [custom_http_router](../../../../examples/http/v11/custom_http_router/index.md).

### protocol::http

[router_match_result](#type-router-match-result)

### protocol::http::router_match_result

[handler](#field-handler) ·
[parametrized_handler](#field-parametrized-handler) ·
[async_handler](#field-async-handler) ·
[async_parametrized_handler](#field-async-parametrized-handler) ·
[authenticate](#field-authenticate)

<a id="api"></a>

## API



<a id="type-router-match-result"></a>

## router_match_result

**TYPE** · *protocol::http*

**Declaration synopsis:**

```cpp
template <typename RQty, typename RSty>
struct router_match_result { ... };
```

Provides the router match result protocol component.

**Template parameters:**

- **RQty:** `typename RQty`.
- **RSty:** `typename RSty`.

**Source:** [include/protocol/http/common/router_match_result.h](../../../../../../include/protocol/http/common/router_match_result.h)

<a id="field-handler"></a>

## handler

**FIELD** · *protocol::http::router_match_result*

```cpp
const detail::router_handler_static<RQty, RSty>* handler{nullptr};
```

Stores the handler value.

**Value:** `{nullptr}`

**Source:** [include/protocol/http/common/router_match_result.h](../../../../../../include/protocol/http/common/router_match_result.h)

<a id="field-parametrized-handler"></a>

## parametrized_handler

**FIELD** · *protocol::http::router_match_result*

```cpp
const detail::router_handler_parametrized<RQty, RSty>* parametrized_handler{nullptr};
```

Stores the parametrized handler value.

**Value:** `{nullptr}`

**Source:** [include/protocol/http/common/router_match_result.h](../../../../../../include/protocol/http/common/router_match_result.h)

<a id="field-async-handler"></a>

## async_handler

**FIELD** · *protocol::http::router_match_result*

```cpp
const detail::router_handler_static_async<RQty, RSty>* async_handler{nullptr};
```

Stores the async handler value.

**Value:** `{nullptr}`

**Source:** [include/protocol/http/common/router_match_result.h](../../../../../../include/protocol/http/common/router_match_result.h)

<a id="field-async-parametrized-handler"></a>

## async_parametrized_handler

**FIELD** · *protocol::http::router_match_result*

```cpp
const detail::router_handler_parametrized_async<RQty, RSty>*
      async_parametrized_handler{nullptr};
```

Stores the async parametrized handler value.

**Value:** `{nullptr}`

**Source:** [include/protocol/http/common/router_match_result.h](../../../../../../include/protocol/http/common/router_match_result.h)

<a id="field-authenticate"></a>

## authenticate

**FIELD** · *protocol::http::router_match_result*

```cpp
const std::function<auth::authentication_result(const RQty&)>*
      authenticate{nullptr};
```

Stores the authenticate value.

**Value:** `{nullptr}`

**Source:** [include/protocol/http/common/router_match_result.h](../../../../../../include/protocol/http/common/router_match_result.h)
