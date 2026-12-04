<a id="rejection-reason"></a>

# rejection_reason



**Header:** [include/protocol/http/v11/rejection_reason.h](../../../../../../include/protocol/http/v11/rejection_reason.h)

This header declares the types and operations listed below.

### protocol::http::v11

[rejection_reason](#enum-rejection-reason)

<a id="api"></a>

## API



<a id="enum-rejection-reason"></a>

## rejection_reason

**ENUM** · *protocol::http::v11*

```cpp
enum class rejection_reason {
  kNone,                  // no rejection (or reason not tracked yet).
  kSyntax,                // malformed message; maps to 400 Bad Request.
  kPayloadTooLarge,       // policy size limit exceeded; maps to 413.
  kUnsupportedFeature,    // valid feature disabled by policy; maps to 501.
  kVersionNotSupported,   // HTTP version above what is spoken; maps to 505.
  kUriTooLong,            // request-target too long; maps to 414.
  kHeaderFieldsTooLarge,  // header section too large; maps to 431.
  kHandlerError,          // user handler threw an exception; maps to 500.
  kExpectationFailed,     // unsupported Expect expectation; maps to 417.
};
```

Records why HTTP processing rejected a message. The decoder and engine use it
to choose the error response; `kNone` means no rejection reason is recorded.

**Values:**

- **kNone:** None. Declaration: `kNone`.
- **kSyntax:** Syntax. Declaration: `kSyntax`.
- **kPayloadTooLarge:** Payload too large. Declaration: `kPayloadTooLarge`.
- **kUnsupportedFeature:** Unsupported feature. Declaration: `kUnsupportedFeature`.
- **kVersionNotSupported:** Version not supported. Declaration: `kVersionNotSupported`.
- **kUriTooLong:** Uri too long. Declaration: `kUriTooLong`.
- **kHeaderFieldsTooLarge:** Header fields too large. Declaration: `kHeaderFieldsTooLarge`.
- **kHandlerError:** Handler error. Declaration: `kHandlerError`.
- **kExpectationFailed:** Expectation failed. Declaration: `kExpectationFailed`.

**Source:** [include/protocol/http/v11/rejection_reason.h](../../../../../../include/protocol/http/v11/rejection_reason.h)
