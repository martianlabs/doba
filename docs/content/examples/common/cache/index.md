<a name="cache-storage"></a>

# Keep a value alive after invalidation

Let's cache the string **Mars**, look it up twice and remove it from the cache. You'll see that a consumer can still read a value it already holds.

<!-- tutorial-run -->

## Check the result

```text
Mars: 1 load
After invalidation, consumer still reads: Mars
After reloading: 2 loads, value Mars
```

## Walk through the example


The [source](../../../../../examples/common/cache/main.cpp) demonstrates the storage used by doba's static-file server
with a small string payload. Two lookups invoke one loader. Invalidation removes
the resident entry and its cost while existing consumers keep **Mars** alive.
A replacement can be admitted before those consumers release their values.

try_get_or_load() invokes an admitted loader synchronously outside the lock.
Requests encountering an active same-key load or the concurrent load limit
bypass loading; the static-file server streams directly in those cases.
Successful loads evict LRU entries to fit the resident entry and cost limits.
Null or failed loaders leave resident entries intact. Invalidation prevents
obsolete loads from publishing over newer ones.

Returned values use the loader's shared_ptr directly. The resident budget excludes
values retained after eviction and loads in progress; it is not a total-memory
bound. Stop/join callers before destroying the cache. Values may outlive it.

See [cache](../../../reference/common/cache.md),
[cache_policies](../../../reference/common/cache_policies.md).

## Make it yours

Change **Mars** to another name in the loader, rebuild and run. Check the load count: the first two lookups share one load; reloading after invalidation brings it to two.
