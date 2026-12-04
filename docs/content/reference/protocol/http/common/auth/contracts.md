<a id="contracts"></a>

# contracts



**Header:** [include/protocol/http/common/auth/contracts.h](../../../../../../../include/protocol/http/common/auth/contracts.h)

This header declares the types and operations listed below.

### protocol::http::auth::contracts

[provider](#concept-provider)

<a id="api"></a>

## API



<a id="concept-provider"></a>

## provider

**CONCEPT** · *protocol::http::auth::contracts*

```cpp
template <typename Aty, typename RQty>
concept provider = requires(const Aty& value, const RQty& request) {
  { value.authenticate(request) } -> std::same_as<authentication_result>;
};
```

Requires a const provider to accept a const request and return exactly `authentication_result`. It does not require `noexcept` or establish runtime thread safety.

**Template parameters:**

- **Aty:** `typename Aty`.
- **RQty:** `typename RQty`.

**Source:** [include/protocol/http/common/auth/contracts.h](../../../../../../../include/protocol/http/common/auth/contracts.h)
