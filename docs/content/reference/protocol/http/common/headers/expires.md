<a id="expires"></a>

# expires



**Header:** [include/protocol/http/common/headers/expires.h](../../../../../../../include/protocol/http/common/headers/expires.h)

Uses `date::check`: accepts its three date layouts, without validating calendar dates or time ranges. It does not calculate freshness.

<a id="api"></a>
<a id="type-expires"></a>

## expires

Stateless checker in `martianlabs::doba::protocol::http::headers`.

<a id="method-check"></a>

## check

```cpp
static constexpr bool check(std::string_view sv);
```

Returns `true` when the supplied value passes the checks above, otherwise `false`. The checker borrows the text for the call and does not retain or modify it.
