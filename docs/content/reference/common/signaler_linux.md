<a id="signaler-linux"></a>

# signaler_linux



**Header:** [include/common/signaler_linux.h](../../../../include/common/signaler_linux.h)

Provides the signaler type.

### common

[signaler](#type-signaler)

### common::signaler

[wait](#method-wait)

<a id="api"></a>

## API



<a id="type-signaler"></a>

## signaler

**TYPE** · *common*

**Declaration synopsis:**

```cpp
class signaler { ... };
```

Provides the signaler type.

**Source:** [include/common/signaler_linux.h](../../../../include/common/signaler_linux.h)

<a id="method-wait"></a>

## wait

**METHOD** · *common::signaler*

```cpp
static void wait();
```

Install temporary handlers for SIGINT and SIGTERM, then block until either
requests shutdown. The loop checks the shared flag every 50 ms; this is not
an exact wakeup deadline. Previous handlers are restored before returning.

Use one application-owned wait at a time: its flag and signal handlers are
process-wide. It does not stop a server itself. Handler installation failure
throws `std::runtime_error`; restoration errors are not reported.

**Returns:** No value (`void`).

**Errors:** Directly throws `std::runtime_error`. Calls made by this operation may propagate additional errors.

**Source:** [include/common/signaler_linux.h](../../../../include/common/signaler_linux.h)
