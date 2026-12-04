<a id="directives"></a>

# directives



**Header:** [include/protocol/http/v11/headers/rules/directives.h](../../../../../../../../include/protocol/http/v11/headers/rules/directives.h)

The transversal "connection directives" rules: they relate the Connection option tokens (the hop-by-hop directives) to other headers, which the intra-header Connection interpreter cannot check alone because it never sees those other headers. Applied by deserialize() after the single header pass has populated the context. Named "directives" (not

### protocol::http::v11::headers::rules

[directives](#type-directives)

### protocol::http::v11::headers::rules::directives

[apply](#method-apply)

<a id="api"></a>

## API



<a id="type-directives"></a>

## directives

**TYPE** · *protocol::http::v11::headers::rules*

**Declaration synopsis:**

```cpp
class directives { ... };
```

The transversal "connection directives" rules: they relate the Connection option tokens (the hop-by-hop directives) to other headers, which the intra-header Connection interpreter cannot check alone because it never sees those other headers. Applied by deserialize() after the single header pass has populated the context. Named "directives" (not

**Source:** [include/protocol/http/v11/headers/rules/directives.h](../../../../../../../../include/protocol/http/v11/headers/rules/directives.h)

<a id="method-apply"></a>

## apply

**METHOD** · *protocol::http::v11::headers::rules::directives*

```cpp
static constexpr verdict apply(const context& ctx);
```

Applies these rules to the supplied state.

**Parameters:**

- **ctx:** Context for this operation. Declaration: `const context& ctx`.

**Returns:** A `verdict` describing the result of applying this header or rule.

**Source:** [include/protocol/http/v11/headers/rules/directives.h](../../../../../../../../include/protocol/http/v11/headers/rules/directives.h)
