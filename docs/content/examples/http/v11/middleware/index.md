<a name="http-middleware"></a>

# HTTP middleware

Build with `DOBA_BUILD_EXAMPLES=ON`. Run `http_middleware 8080` for synchronous
composition or `http_middleware 8080 async` for asynchronous composition.
Press Enter to stop.

```sh
curl -i http://127.0.0.1:8080/hello
curl -i http://127.0.0.1:8080/item/42
curl -i http://127.0.0.1:8080/missing
```

`/hello` returns `hello`; `/item/42` returns `42`. Every decoded request,
including the missing route, gets `X-Middleware: global`. The route chain writes
`route` first, then the global chain overwrites it on the way out. In async mode,
the parameterized handler yields before building its response; after code waits
for completion.

The [source](../../../../../../examples/http/v11/middleware/main.cpp) demonstrates configured instances, a global chain, a route
chain and both execution models. Read the [API contracts](../../../../reference/protocol/http/common/middleware_chain.md)
for authentication, concurrency, short-circuiting and cancellation.
