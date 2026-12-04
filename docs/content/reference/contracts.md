<a id="contracts"></a>

# contracts



**Header:** [include/contracts.h](../../../include/contracts.h)

This header declares the types and operations listed below.

### contracts

[http_server](#concept-http-server)

<a id="api"></a>

## API



<a id="concept-http-server"></a>

## http_server

**CONCEPT** · *contracts*

```cpp
template <typename RQty, typename RSty, typename ROty, typename ENty,
          template <typename, typename> class TRty>
concept http_server =
    protocol::http::v11::contracts::request<RQty> &&
    protocol::http::v11::contracts::response<RSty> &&
    protocol::http::v11::contracts::router<ROty, RQty, RSty> &&
    std::constructible_from<ENty, const typename ENty::policies_type&,
                            const ROty&> &&
    transport::contracts::transport<
        TRty<ENty, protocol::http::v11::detail::engine_factory<ENty, ROty>>, ENty,
        protocol::http::v11::detail::engine_factory<ENty, ROty>>;
```

HTTP/1.1 server composition contract.

**Template parameters:**

- **RQty:** `typename RQty`.
- **RSty:** `typename RSty`.
- **ROty:** `typename ROty`.
- **ENty:** `typename ENty`.
- **TRty:** `template <typename, typename> class TRty`.

**Source:** [include/contracts.h](../../../include/contracts.h)
