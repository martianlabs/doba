<a name="response-headers"></a>

# Set and replace response headers

Let's add a header, replace its value and remove another one. You'll check the final response rather than guess which operation won.

<!-- tutorial-run -->

## Walk through the example

The example adds, replaces, reads, and removes response fields. Header-name
comparison is case-insensitive.

<a name="route"></a>


## Route


- `GET /headers` returns `X-Example: replaced`; `X-Remove` is absent.

<a name="try-it"></a>

## Try it


```text
curl -i http://localhost:8080/headers
```

## Make it yours

Change the replacement value in the source, rebuild and restart. Look for your value in **X-Example** and confirm **X-Remove** is still absent.
