<a id="last-modified"></a>

# last_modified



**Header:** [include/protocol/http/common/headers/last_modified.h](../../../../../../../include/protocol/http/common/headers/last_modified.h)

Uses `date::check` for the three supported date layouts, without validating calendar dates or time ranges.

<a id="api"></a>
<a id="type-last-modified"></a>

## last_modified

Stateless checker in `martianlabs::doba::protocol::http::headers`.

<a id="method-check"></a>

## check

```cpp
static constexpr bool check(std::string_view sv);
```

Returns `true` when the supplied value passes the checks above, otherwise `false`. The checker borrows the text for the call and does not retain or modify it.
