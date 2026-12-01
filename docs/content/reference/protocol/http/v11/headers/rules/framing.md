<a id="framing"></a>

# framing



**Header:** [include/protocol/http/v11/headers/rules/framing.h](../../../../../../../../include/protocol/http/v11/headers/rules/framing.h)

Transversal framing rules that span Content-Length and Transfer-Encoding, which no single intra-header interpreter can decide because they need both headers at once. Applied by the coordinator after every intra-header interpreter has run and the context has been populated.

### protocol::http::v11::headers::rules

[framing](#type-framing)

### protocol::http::v11::headers::rules::framing

[apply](#method-apply)

<a id="api"></a>

## API



<a id="type-framing"></a>

## framing

**TYPE** · *protocol::http::v11::headers::rules*

**Declaration synopsis:**

```cpp
class framing { ... };
```

Transversal framing rules that span Content-Length and Transfer-Encoding, which no single intra-header interpreter can decide because they need both headers at once. Applied by the coordinator after every intra-header interpreter has run and the context has been populated.

**Source:** [include/protocol/http/v11/headers/rules/framing.h](../../../../../../../../include/protocol/http/v11/headers/rules/framing.h)

<a id="method-apply"></a>

## apply

**METHOD** · *protocol::http::v11::headers::rules::framing*

```cpp
static constexpr verdict apply(const context& ctx);
```

Applies these rules to the supplied state.

**Parameters:**

- **ctx:** Context for this operation. Declaration: `const context& ctx`.

**Returns:** A `verdict` describing the result of applying this header or rule.

**Source:** [include/protocol/http/v11/headers/rules/framing.h](../../../../../../../../include/protocol/http/v11/headers/rules/framing.h)
