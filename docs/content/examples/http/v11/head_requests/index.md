<a name="head-requests"></a>

# Get headers without a body

Let's ask for the same resource with GET and HEAD. You'll keep its representation headers while leaving the body out of the HEAD reply.

<!-- tutorial-run -->

## Walk through the example

The example registers the same representation handler for `GET` and `HEAD`.
The server preserves representation headers while suppressing the `HEAD` body.

<a name="try-it"></a>


## Try it


```text
curl -i http://localhost:8080/resource
curl -I http://localhost:8080/resource
```

The `HEAD` response has the same `Content-Length` as `GET` and no message body.

## Make it yours

Compare **Content-Length** in both replies. It should describe the same resource even though HEAD sends no body.
