<a name="custom-http-request"></a>

# Add information to your HTTP request

Let's give the request an extra value derived from **X-Client-Tag**. You'll send the header, leave it out and read the difference in the handler's reply.

<!-- tutorial-run -->

## Walk through the example

This server supplies its own request type to *http_server*. Its *from*
factory builds doba's HTTP/1.1 request, then records whether the
*X-Client-Tag* header was present. The handler reads that extra value.
The default response and router types remain in use.

<a name="try-it"></a>


## Try it


Send these requests from your second terminal:

```text
curl http://localhost:8080/hello
curl -H "X-Client-Tag: demo" http://localhost:8080/hello
```

The first response body is *untagged*; the second is *tagged*. Run one
TCP example at a time because they use the same port.

## Make it yours

Change the header value and try again. This example records whether the header is present, so the reply should still be **tagged**.
