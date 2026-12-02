<a name="wildcard-routes"></a>

# Catch a family of URLs

Let's handle every path below **/assets/** with one route. You'll send requests at different depths and inspect the path in the reply.

<!-- tutorial-run -->

## Walk through the example

The example registers a route whose final segment is a wildcard. The handler
receives every request below `/assets/` and can inspect the complete path
through the request object.

<a name="route"></a>


## Route


- `GET /assets/*` returns the requested asset path.
- `/assets/`, `/assets/logo.svg`, and nested paths match the route.
- `/assets` does not match because the wildcard follows a slash.

<a name="try-it"></a>

## Try it


```text
curl -i http://localhost:8080/assets/logo.svg
curl -i http://localhost:8080/assets/images/logo.svg
```

## Make it yours

Request **/assets/** and **/assets** separately. The first should match; the second has no trailing slash and should not. This handler reports paths; it does not serve files.
