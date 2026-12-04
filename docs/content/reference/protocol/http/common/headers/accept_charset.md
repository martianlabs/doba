<a id="accept-charset"></a>

# accept_charset



**Header:** [include/protocol/http/common/headers/accept_charset.h](../../../../../../../include/protocol/http/common/headers/accept_charset.h)

Checks charset tokens with an optional `;q=` weight. It checks syntax, without looking up supported character sets.

<a id="api"></a>
<a id="type-accept-charset"></a>

## accept_charset

Stateless checker in `martianlabs::doba::protocol::http::headers`.

<a id="method-check"></a>

## check

```cpp
static constexpr bool check(std::string_view sv);
```

Returns `true` when the supplied value passes the checks above, otherwise `false`. The checker borrows the text for the call and does not retain or modify it.

List parsing skips empty comma elements and respects quoted commas. Spaces/tabs are trimmed before commas and after separators, but not uniformly at the outer edges; pass the field value after HTTP field-level trimming.
