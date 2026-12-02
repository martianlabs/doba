# Wrap a handler with middleware

<a name="http-middleware"></a>

Want several routes to share some behavior? Let's put middleware around them. You'll run a global chain and a route chain, then see their order in a response header.

<!-- tutorial-run -->

## Look at the replies

```sh
curl -i http://127.0.0.1:8080/hello
curl -i http://127.0.0.1:8080/item/42
curl -i http://127.0.0.1:8080/missing
```

The first two bodies are **hello** and **42**. The missing route returns **404**. Look for **X-Middleware: global** in all three replies: the global chain also sees decoded requests with no matching route.

## Follow the way out

Open the complete source linked above. The route chain writes **route** to the header first. The global chain runs its after code later and replaces it with **global**. That's why the final header has the global value.

Here is that part of the checked-in example:

<!-- include-source: examples/http/v11/middleware/main.cpp#header-middleware -->

## Try the async version

Press Enter to stop the server. Add **async** after **8080** in your launch command and start it again. Send the same requests. You should get the same bodies and headers, even though the parameterized handler yields before replying; the after code waits for it to finish.

Change the global header value in the source, rebuild and check all three URLs again. You can see the shared behavior without editing each handler.

For short-circuiting, authentication and cancellation rules, keep the [middleware contract](../../../../reference/protocol/http/common/middleware_chain.md) nearby. Next, you'll encrypt the connection.
