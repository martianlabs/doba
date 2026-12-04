# What do you want to build?

<a name="examples"></a>

Pick a task and try it. Each runnable tutorial has its own build command, launch command and a way to see what happened.

First time here? [Choose a learning path](../learn/index.md) and follow its **Next step** links. You don't need to read this whole list.

## Your own protocol or transport

- [Build a line-based protocol over TCP](../extend/protocols.md).
- [Put that protocol over TLS](protocol/tls_echo/index.md).
- [Run an engine with an in-memory transport](../extend/transports.md).
- [Give an engine processing turns](http/v11/processing_turns/index.md).

## A server with the included HTTP engine

The [HTTP learning path](../learn/getting-started.md) starts with one reply and builds up from there. Already know the basics? Jump to a task:

- **Handle URLs:** [static routes](http/v11/static_routes/index.md), [path parameters](http/v11/parametrized_routes/index.md), [wildcards](http/v11/wildcard_routes/index.md), [controllers](http/v11/controllers/index.md).
- **Read a request:** [request information](http/v11/request_information/index.md), [query parameters](http/v11/query_parameters/index.md), [headers](http/v11/request_headers/index.md), [cookies](http/v11/cookies/index.md).
- **Receive data:** [text bodies](http/v11/request_body_text/index.md), [binary bodies](http/v11/request_body_binary/index.md), [request limits](http/v11/request_limits/index.md).
- **Send a reply:** [status codes](http/v11/response_statuses/index.md), [headers](http/v11/response_headers/index.md), [body values](http/v11/response_body_values/index.md), [writers](http/v11/response_body_writers/index.md), [large bodies](http/v11/large_response_bodies/index.md), [HEAD requests](http/v11/head_requests/index.md).
- **Serve files:** [downloads](http/v11/file_download/index.md), [static files](http/v11/static_file_server/index.md).
- **Share behavior:** [middleware](http/v11/middleware/index.md), [Basic authentication](http/v11/basic_auth/index.md), [Bearer authentication](http/v11/bearer_auth/index.md).
- **Wait without blocking a handler:** [async routes](http/v11/async_routes/index.md).
- **Encrypt the connection:** [HTTPS](http/v11/https_hello_world/index.md).
- **Change an HTTP building block:** [request](http/v11/custom_http_request/index.md), [response](http/v11/custom_http_response/index.md), [router](http/v11/custom_http_router/index.md).

## A useful building block

[Common utilities](common/index.md) covers readers, writers, storage, files, caching, coroutines and dates. You can use these outside HTTP too.
