<a id="location"></a>

# location



**Header:** [include/protocol/http/common/headers/location.h](../../../../../../../include/protocol/http/common/headers/location.h)

Checks a URI reference, including relative references and fragments. An empty reference is accepted. It does not resolve or follow the reference.

<a id="api"></a>
<a id="type-location"></a>

## location

Stateless checker in `martianlabs::doba::protocol::http::headers`.

<a id="method-check"></a>

## check

```cpp
static constexpr bool check(std::string_view sv);
```

Returns `true` when the supplied value passes the checks above, otherwise `false`. The checker borrows the text for the call and does not retain or modify it.
