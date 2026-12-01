<a id="etag"></a>

# etag



**Header:** [include/protocol/http/common/headers/etag.h](../../../../../../../include/protocol/http/common/headers/etag.h)

Checks a quoted entity tag, optionally prefixed by uppercase `W/`. This does not compare tags or check a resource version.

<a id="api"></a>
<a id="type-etag"></a>

## etag

Stateless checker in `martianlabs::doba::protocol::http::headers`.

<a id="method-check"></a>

## check

```cpp
static constexpr bool check(std::string_view sv);
```

Returns `true` when the supplied value passes the checks above, otherwise `false`. The checker borrows the text for the call and does not retain or modify it.
