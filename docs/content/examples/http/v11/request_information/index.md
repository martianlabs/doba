<a name="request-information"></a>

# See how a request was parsed

Let's ask the server what it received. You'll inspect the method, path and host, then send a different request-target form to the same route.

<!-- tutorial-run -->

## Walk through the example

The example reads the request method, absolute path, request-target form,
host, port, host type, and connection-close preference from `request`.

<a name="route"></a>


## Route


- `GET /request` returns the parsed request information as plain text.

The returned string views remain backed by the request object and are consumed
inside the route handler.

<a name="try-it"></a>

## Try it


```text
curl -i -H "Connection: close" http://localhost:8080/request
curl -i --request-target "http://localhost:8080/request"  http://localhost:8080/request
```

The first request uses origin-form. The second uses absolute-form and is
routed to the same absolute path.

## Make it yours

Repeat the first request without **Connection: close**. Compare the close preference in the replies while the route stays the same.
