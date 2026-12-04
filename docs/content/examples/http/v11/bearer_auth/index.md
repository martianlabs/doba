<a name="bearer-authentication"></a>

# Protect a route with a bearer token

Let's keep a health endpoint public and protect another route with a token. You'll see your application validator decide whether the handler may run.

<!-- tutorial-run -->

## Walk through the example

Register a Bearer provider with an application validator, then select
it for **GET /private**. **GET /health** stays public. See the
[source](../../../../../../examples/http/v11/bearer_auth/main.cpp) for the complete server and the
[Bearer API reference](../../../../reference/protocol/http/common/auth/bearer.md)
for its constructor and authentication method.

The hard-coded credentials are for this demo. Use TLS to protect credentials
in deployments using `https_server<>` with the optional TLS target, or an
external TLS terminator. See the [HTTPS example](../https_hello_world/index.md).
This TCP example binds to loopback for local testing.

The server listens on port 8080 until interrupted. Run one authentication
example at a time.

<a name="try-it"></a>

## Try it


```text
curl -i http://localhost:8080/health
curl -i -H "Authorization: Bearer demo-token" http://localhost:8080/private
curl -i http://localhost:8080/private
curl -i -H "Authorization: Bearer wrong" http://localhost:8080/private
```

The first request returns **200** with **ok**. Valid credentials return
**200** with **Authenticated with Bearer**. Missing or rejected credentials
return **401** with a **WWW-Authenticate** challenge for Bearer; the
protected handler does not run.

## Make it yours

Replace **demo-token** in the request with a different value. The private route should return **401** while the health route still works.
