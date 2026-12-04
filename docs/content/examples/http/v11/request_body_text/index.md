# Receive a message

<a name="text-request-bodies"></a>
<a name="route"></a>
<a name="try-it"></a>

Sometimes a URL isn't enough. Let's accept a text body and send it straight back. You'll use a reader to collect the bytes the client sends.

<!-- tutorial-run -->

## Send some text

```sh
curl -i --data-binary "hello doba" http://localhost:8080/echo
```

You should get **200 OK** and **hello doba** in the body. **--data-binary** makes curl send a POST without rewriting the text.

## Follow the body reader

Open the complete source linked above. The handler gets the request's body reader and reads into a buffer until it reaches the end. Each read tells it how many bytes arrived; that count decides how much to append.

The reader also works when the client sends a chunked body. Try the same message with a different framing:

```sh
curl -i -H "Transfer-Encoding: chunked" --data-binary "hello doba" http://localhost:8080/echo
```

The reply should still be **hello doba**. Your handler reads the message body, not the chunk markers.

Here is that part of the checked-in example:

<!-- include-source: examples/http/v11/request_body_text/main.cpp#echo-handler -->

## Make it yours

Send a different message and check that the reply matches it. Then add a prefix to **text** before **set_body(text)** in the source, rebuild and restart. You should now get your prefix followed by the message. For arbitrary bytes, follow the [binary body tutorial](../request_body_binary/index.md); before accepting larger inputs, try [request limits](../request_limits/index.md).

Next, you'll choose the kind of body your server sends back.
