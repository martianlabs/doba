<a name="request-information"></a>

# Request information


This example reads the request method, absolute path, request-target form,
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
curl -i --request-target "http://localhost:8080/request" \
  http://localhost:8080/request
```

The first request uses origin-form. The second uses absolute-form and is
routed to the same absolute path.
