<a name="response-statuses"></a>

# Choose a status code

Let's return a created resource, a redirect and an empty reply. You'll check which status and headers tell the client what happened.

<!-- tutorial-run -->

## Walk through the example

The example uses response status helpers. Headers appear only where the status
semantics require them.

<a name="routes"></a>


## Routes


- `POST /resources` returns `201 Created` and `Location: /resources/1`.
- `GET /redirect` returns `307 Temporary Redirect` and a location.
- `DELETE /resources/1` returns `204 No Content` without a body.

<a name="try-it"></a>

## Try it


```text
curl -i -X POST http://localhost:8080/resources
curl -i http://localhost:8080/redirect
curl -i -X DELETE http://localhost:8080/resources/1
```

## Make it yours

Add **-L** to the redirect request to let curl follow it. Compare that with the original command, which lets you inspect the redirect itself.
