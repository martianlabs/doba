<a id="routing"></a>

# routing



**Header:** [include/protocol/http/v11/headers/rules/routing.h](../../../../../../../../include/protocol/http/v11/headers/rules/routing.h)

Transversal routing rules that reconcile the request-target with the Host header, which the intra-header Host interpreter cannot decide alone because it never sees the request line. Applied by deserialize() after the single header pass has populated the context.

### protocol::http::v11::headers::rules

[routing](#type-routing)

### protocol::http::v11::headers::rules::routing

[apply](#method-apply)

<a id="api"></a>

## API



<a id="type-routing"></a>

## routing

**TYPE** · *protocol::http::v11::headers::rules*

**Declaration synopsis:**

```cpp
class routing { ... };
```

Transversal routing rules that reconcile the request-target with the Host header, which the intra-header Host interpreter cannot decide alone because it never sees the request line. Applied by deserialize() after the single header pass has populated the context.

**Source:** [include/protocol/http/v11/headers/rules/routing.h](../../../../../../../../include/protocol/http/v11/headers/rules/routing.h)

<a id="method-apply"></a>

## apply

**METHOD** · *protocol::http::v11::headers::rules::routing*

```cpp
static constexpr verdict apply(const context& ctx);
```

Applies these rules to the supplied state.

**Parameters:**

- **ctx:** Context for this operation. Declaration: `const context& ctx`.

**Returns:** A `verdict` describing the result of applying this header or rule.

**Source:** [include/protocol/http/v11/headers/rules/routing.h](../../../../../../../../include/protocol/http/v11/headers/rules/routing.h)
