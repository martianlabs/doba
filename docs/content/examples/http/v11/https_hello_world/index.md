# Add TLS to your HTTP server

<a name="https-hello-world"></a>

Let's make the connection HTTPS. You'll build the TLS example, create a local certificate and verify a reply with curl. The HTTP handler still does the familiar job of building a response.

<!-- tutorial-run -->

## Ask for an encrypted hello

From a second terminal in your doba checkout, run:

```sh
curl --cacert out/tutorial-certs/localhost.pem https://localhost:8443/hello
curl --cacert out/tutorial-certs/localhost.pem https://localhost:8443/wait/7
```

The replies should be **hello over TLS** and **7**. Use **localhost**, matching the certificate you created above. **--cacert** tells curl to trust that certificate for this exercise.

## Follow the pieces

Open the complete source linked above. The TLS policies point to the certificate and unencrypted private key. Credentials load before the server starts listening. The example advertises **HTTP/1.1** through ALPN.

The **/wait/:id** handler waits ten milliseconds before replying. TLS forwards the engine's processing turns through the TCP workers, so both synchronous and cooperative handlers use the same HTTP engine.

## Make it yours

Try **/wait/42**. You should get **42**. Then change **hello over TLS** in the source, rebuild and restart, and check **/hello** again.

You've finished the HTTP path. Pick your next task from [all tutorials](../../../index.md), or read [limits and operation](../../../../learn/limits-and-operation.md) before deploying. For certificate configuration and plaintext budgets, use the [TLS contract](../../../../reference/transport/tls.md).

The executable accepts an optional final port argument instead of **8443**. The [TLS integration test](../../../../../../tests/integration/tls/examples_wire.cpp) also runs it with a verified client.
