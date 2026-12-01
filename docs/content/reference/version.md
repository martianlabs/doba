<a id="version"></a>

# version



**Header:** [include/version.h](../../../include/version.h)

Defines the preprocessor values listed below.

### doba

[DOBA_VERSION_MAJOR](#macro-doba-version-major) ·
[DOBA_VERSION_MINOR](#macro-doba-version-minor) ·
[DOBA_VERSION_PATCH](#macro-doba-version-patch) ·
[DOBA_VERSION_STRINGIFY_IMPL](#macro-doba-version-stringify-impl) ·
[DOBA_VERSION_STRINGIFY](#macro-doba-version-stringify) ·
[DOBA_VERSION](#macro-doba-version)

<a id="api"></a>

## API



<a id="macro-doba-version-major"></a>

## DOBA_VERSION_MAJOR

**MACRO** · *doba*

```cpp
#define DOBA_VERSION_MAJOR 0
```

Defines the doba version major preprocessor value.

**Value:** `0`

**Source:** [include/version.h](../../../include/version.h)

<a id="macro-doba-version-minor"></a>

## DOBA_VERSION_MINOR

**MACRO** · *doba*

```cpp
#define DOBA_VERSION_MINOR 1
```

Defines the doba version minor preprocessor value.

**Value:** `1`

**Source:** [include/version.h](../../../include/version.h)

<a id="macro-doba-version-patch"></a>

## DOBA_VERSION_PATCH

**MACRO** · *doba*

```cpp
#define DOBA_VERSION_PATCH 0
```

Defines the doba version patch preprocessor value.

**Value:** `0`

**Source:** [include/version.h](../../../include/version.h)

<a id="macro-doba-version-stringify-impl"></a>

## DOBA_VERSION_STRINGIFY_IMPL

**MACRO** · *doba*

```cpp
#define DOBA_VERSION_STRINGIFY_IMPL(value) #value
```

Defines the doba version stringify impl preprocessor value.

**Value:** `#value`

**Source:** [include/version.h](../../../include/version.h)

<a id="macro-doba-version-stringify"></a>

## DOBA_VERSION_STRINGIFY

**MACRO** · *doba*

```cpp
#define DOBA_VERSION_STRINGIFY(value) DOBA_VERSION_STRINGIFY_IMPL(value)
```

Defines the doba version stringify preprocessor value.

**Value:** `DOBA_VERSION_STRINGIFY_IMPL(value)`

**Source:** [include/version.h](../../../include/version.h)

<a id="macro-doba-version"></a>

## DOBA_VERSION

**MACRO** · *doba*

```cpp
#define DOBA_VERSION \
  DOBA_VERSION_STRINGIFY(DOBA_VERSION_MAJOR) "." \
  DOBA_VERSION_STRINGIFY(DOBA_VERSION_MINOR) "." \
  DOBA_VERSION_STRINGIFY(DOBA_VERSION_PATCH)
```

Defines the doba version preprocessor value.

**Value:** `"0.1.0"`, formed by expanding and stringifying the three numeric
version macros. This is the header version, not evidence of a published tag.

**Source:** [include/version.h](../../../include/version.h)
