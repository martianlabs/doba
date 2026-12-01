<a name="common-utilities"></a>

# Common utilities


These examples demonstrate public APIs in `martianlabs::doba::common` that can
be used independently of HTTP. Build them from the repository root as
described in the [examples index](../index.md), then run the target named by
each directory.

| Example | Demonstrates |
| --- | --- |
| `byte_storage` | In-memory storage that spills to a temporary file. |
| `writer` | Incremental writing and ownership transfer. |
| `reader` | Borrowed byte reading and end-of-input handling. |
| [task_execution](task_execution/index.md) | Controlled coroutine ownership. |
| `filesystem` | Confined file opening and direct reading with owned handles. |
| [cache](cache/index.md) | Generic concurrent caching, invalidation and retained ownership. |
| `date_server` | Cached HTTP-date production and lifecycle. |
