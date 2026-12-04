# Encrypt your protocol with TLS

<a name="custom-protocol-over-tls"></a>

Your engine decides where a line ends. TLS handles encrypted delivery. Let's put those two pieces together and check a reply without introducing HTTP.

New to the engine? Start with [the TCP echo tutorial](../../../extend/protocols.md). This example uses the same kind of line-based conversation, with its own complete source.

<!-- tutorial-run -->

## Connect with a verified client

In a second terminal at the doba checkout root, run this as one command on Linux or Windows:

```sh
openssl s_client -connect localhost:8443 -servername localhost -CAfile out/tutorial-certs/localhost.pem -verify_return_error -verify_hostname localhost
```

Type **hello**, then press Enter. You should receive **echo: hello**. The client trusts the local certificate you generated above and checks that it matches **localhost**. Press Ctrl+C to leave the client.

## See what stayed with the engine

Open the complete source linked above. The engine still owns line framing, unfinished input and its **4096-byte** line limit. Its input and processing methods return an empty **processing_result** because this example has no deferred work. TLS handles records and credentials; TCP handles sockets and workers.

## Make it yours

Try another line, then change the echo prefix in the source, rebuild and reconnect. The reply should change while certificate verification works as before.

You've finished the custom protocol path. Use the [verification checklist](../../../extend/verification.md) before growing the experiment into an integration, or pick [another tutorial](../../index.md).

The executable accepts an optional final port argument instead of **8443**. See the [TLS contract](../../../reference/transport/tls.md) for budgets and lifetime rules, and the [TLS integration test](../../../../../tests/integration/tls/examples_wire.cpp) for a verified wire test.
