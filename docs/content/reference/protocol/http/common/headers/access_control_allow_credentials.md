<a id="access-control-allow-credentials"></a>

# access_control_allow_credentials



**Header:** [include/protocol/http/common/headers/access_control_allow_credentials.h](../../../../../../../include/protocol/http/common/headers/access_control_allow_credentials.h)

Accepts exactly the lowercase string `true`, without surrounding whitespace.

<a id="api"></a>
<a id="type-access-control-allow-credentials"></a>

## access_control_allow_credentials

Stateless checker in `martianlabs::doba::protocol::http::headers`.

<a id="method-check"></a>

## check

```cpp
static constexpr bool check(std::string_view sv);
```

Returns `true` when the supplied value passes the checks above, otherwise `false`. The checker borrows the text for the call and does not retain or modify it.
