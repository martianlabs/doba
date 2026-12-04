# cache_policies



**Header:** [include/common/cache_policies.h](../../../../include/common/cache_policies.h)

Limits copied when constructing the [cache](cache.md). Zero in any limit
disables admission. Existing consumers retain their shared values.

<a id="api"></a>

## API



<a id="type-cache-policies"></a>

## cache_policies

```cpp
struct cache_policies {
  std::size_t max_entries = 1024;
  std::size_t max_cost = 512 * 1024 * 1024;
  std::size_t max_loads = 16;
};
```

<a id="max-entries"></a>

## max_entries

Maximum resident entries.

<a id="max-cost"></a>

## max_cost

Maximum resident declared cost: 512 MiB by default when costs are bytes.
Enforced at publication by LRU eviction. Excludes running loads and values
retained by responses after eviction, as well as key, allocator and
control-block overhead. It does not bound process RSS.

<a id="max-loads"></a>

## max_loads

Maximum simultaneous cache loaders, including invalidated loaders still running.
A same-key active load or exhausted load limit causes immediate bypass of loading.
There is no expiration policy; the static-file server revalidates metadata.
