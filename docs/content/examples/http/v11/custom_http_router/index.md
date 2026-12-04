<a name="custom-http-router"></a>

# Give a route another name

Let's make **/alias** select the same route as **/hello**. You'll replace the router while keeping the included request and response types.

<!-- tutorial-run -->

## Walk through the example

This server supplies its own router type to *http_server*. The router
stores handlers in doba's HTTP router and treats */alias* as */hello*
when selecting a route or listing allowed methods. Its *match* method
returns the shared *router_match_result* type. The default request and
response types remain in use.

<a name="try-it"></a>


## Try it


Send these requests from your second terminal:

```text
curl -i http://localhost:8080/hello
curl -i http://localhost:8080/alias
curl -i -X POST http://localhost:8080/alias
```

Both GET requests return *200 OK* with *hello*. POST returns
*405 Method Not Allowed* with *Allow: GET*. Run one TCP example at a time.

## Make it yours

Request both paths with GET, then POST to the alias. GET should return the same body; POST should report **405** with **Allow: GET**.
