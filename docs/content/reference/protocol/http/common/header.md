<a id="header"></a>

# header



**Header:** [include/protocol/http/common/header.h](../../../../../../include/protocol/http/common/header.h)

This header declares the types and operations listed below.

### protocol::http

[header](#alias-header) ·
[header_view](#alias-header-view)

<a id="api"></a>

## API



<a id="alias-header"></a>

## header

**ALIAS** · *protocol::http*

```cpp
using header = std::pair<std::string, std::string>;
```

Owns the header name in `first` and value in `second`. The pair itself does not validate, trim, or compare names case-insensitively.

**Source:** [include/protocol/http/common/header.h](../../../../../../include/protocol/http/common/header.h)

<a id="alias-header-view"></a>

## header_view

**ALIAS** · *protocol::http*

```cpp
using header_view = std::pair<std::string_view, std::string_view>;
```

Borrows the header name and value. Both backing strings must remain alive and unchanged while the views are used. The pair does not validate or normalize either component.

**Source:** [include/protocol/http/common/header.h](../../../../../../include/protocol/http/common/header.h)
