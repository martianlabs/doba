<a id="deserialization"></a>

# deserialization



**Header:** [include/protocol/deserialization.h](../../../../include/protocol/deserialization.h)

This header declares the types and operations listed below.

### protocol

[deserialization_status](#enum-deserialization-status)

<a id="api"></a>

## API



<a id="enum-deserialization-status"></a>

## deserialization_status

**ENUM** · *protocol*

```cpp
enum class deserialization_status {
  kSucceeded,        // everything went fine.
  kInvalidSource,    // source data is invalid.
  kMoreBytesNeeded,  // more bytes are needed to perform de-serialization.
};
```

This enum class holds the result code on protocol deserialization.

**Values:**

- **kSucceeded:** Succeeded. Declaration: `kSucceeded`.
- **kInvalidSource:** Invalid source. Declaration: `kInvalidSource`.
- **kMoreBytesNeeded:** More bytes needed. Declaration: `kMoreBytesNeeded`.

**Source:** [include/protocol/deserialization.h](../../../../include/protocol/deserialization.h)
