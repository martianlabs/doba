<a name="parametrized-routes"></a>

# Read values from the path

Let's put a resource ID and a yes/no choice in the URL. You'll see doba convert each path segment before calling your handler.

<!-- tutorial-run -->

## Walk through the example

The example registers a route with typed path parameters. Doba converts the
`id` segment to `std::uint64_t` and the `detailed` segment to `bool` before
invoking the handler. A path only matches when every conversion succeeds.

<a name="route"></a>


## Route


- `GET /resources/:id/:detailed` returns the selected resource.
- `detailed` accepts `true`, `false`, `1`, or `0` case-insensitively.

<a name="try-it"></a>

## Try it


```text
curl -i http://localhost:8080/resources/42/true
curl -i http://localhost:8080/resources/42/false
```

An invalid typed segment does not match the route:

```text
curl -i http://localhost:8080/resources/not-a-number/true
```

## Make it yours

Try **/resources/7/true**, then **/resources/7/0**. Both should match. Try a word where the number belongs: an invalid conversion should leave the route unmatched.
