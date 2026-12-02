<a name="cookies"></a>

# Read and set cookies

Let's send two cookies, read them in a handler and set cookies in the response. You'll see the difference between the request cookie field and separate **Set-Cookie** fields.

<!-- tutorial-run -->

## Walk through the example

The example covers lookup of one request cookie, iteration over all
request cookies, and multiple `Set-Cookie` response fields.

<a name="route"></a>


## Route


- `GET /cookies` returns the received cookies and sets `session` and `theme`.

Each cookie set by the response uses a separate `Set-Cookie` field.

<a name="try-it"></a>

## Try it


```text
curl -i  --cookie "session=client-session; language=en"  http://localhost:8080/cookies
```

## Make it yours

Change the request session value and send it again. Look for your value in the body and separate **Set-Cookie** fields for **session** and **theme** in the response.
