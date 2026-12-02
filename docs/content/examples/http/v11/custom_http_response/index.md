<a name="custom-http-response"></a>

# Give your HTTP response a helper

Let's add a **json_200** helper to a custom response type. You'll call it from a handler and inspect the status, content type and JSON body.

<!-- tutorial-run -->

## Walk through the example

This server supplies its own response type to *http_server*. The
*json_200* method builds a JSON response through doba's HTTP/1.1 response.
The class also returns its own type from every fluent method required by
the [response contract](../../../../../../include/protocol/http/v11/contracts.h).
The default request and router types remain in use.

<a name="try-it"></a>


## Try it


Send these requests from your second terminal:

```text
curl -i http://localhost:8080/hello
```

The response is *200 OK*, has *Content-Type: application/json*, and
contains `{"message":"hello"}`. Run one TCP example at a time.

## Make it yours

Change the message passed to **json_200** in the source, rebuild and request **/hello** again. Check that the content type stays JSON while the message changes.
