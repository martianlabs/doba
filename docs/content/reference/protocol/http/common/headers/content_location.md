<a id="content-location"></a>

# content_location



**Header:** [include/protocol/http/common/headers/content_location.h](../../../../../../../include/protocol/http/common/headers/content_location.h)

Checks a URI reference without a fragment. Empty and relative references are accepted; this does not resolve a URL or open a file.

<a id="api"></a>
<a id="type-content-location"></a>

## content_location

Stateless checker in `martianlabs::doba::protocol::http::headers`.

<a id="method-check"></a>

## check

```cpp
static constexpr bool check(std::string_view sv);
```

Returns `true` when the supplied value passes the checks above, otherwise `false`. The checker borrows the text for the call and does not retain or modify it.
