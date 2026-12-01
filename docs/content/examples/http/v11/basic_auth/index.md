<a name="basic-authentication"></a>

# Basic authentication


Register a Basic provider with an application validator, then select
it for **GET /private**. **GET /health** stays public. See the
[source](../../../../../../examples/http/v11/basic_auth/main.cpp) for the complete server and the
[Basic API reference](../../../../reference/protocol/http/common/auth/basic.md)
for its constructor and authentication method.

The hard-coded credentials are for this demo. Use TLS to protect credentials
in deployments using `https_server<>` with the optional TLS target, or an
external TLS terminator. See the [HTTPS example](../https_hello_world/index.md).
This TCP example binds to loopback for local testing.

<a name="run-it"></a>

## Run it


From the repository root:

```text
cmake --preset msvc-debug
cmake --build --preset build-debug --target basic_auth
./out/build/msvc-debug/examples/http/v11/basic_auth/basic_auth.exe
```

The server listens on port 8080 until interrupted. Run one authentication
example at a time.

<a name="try-it"></a>

## Try it


```text
curl -i http://localhost:8080/health
curl -i -u alice:secret http://localhost:8080/private
curl -i http://localhost:8080/private
curl -i -u alice:wrong http://localhost:8080/private
```

The first request returns **200** with **ok**. Valid credentials return
**200** with **Authenticated with Basic**. Missing or rejected credentials
return **401** with a **WWW-Authenticate** challenge for Basic; the
protected handler does not run.
