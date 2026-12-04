<a name="hello-world"></a>

# Run the smallest HTTP example

Want a quick working server? Let's build the bundled hello example and ask it for a reply. For a guided start with a code walkthrough, use [Get your first reply](../../../../learn/getting-started.md).

<!-- tutorial-run -->

## Walk through the example

This is the smallest HTTP/1.1 server example. It shows how to register a
route, build a response through chained mutators, and start the server.

<a name="route"></a>


## Route


- `GET /hello` returns `200 OK`, two response headers, and the body `ok`.

<a name="try-it"></a>

## Try it


```text
curl -i http://localhost:8080/hello
```

## Make it yours

Change **set_body("ok")** in the source, rebuild and restart. The same request should return your new message.
