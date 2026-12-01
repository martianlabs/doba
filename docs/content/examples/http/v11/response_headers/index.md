<a name="response-headers"></a>

# Response headers


This example adds, replaces, reads, and removes response fields. Header-name
comparison is case-insensitive.

<a name="route"></a>

## Route


- `GET /headers` returns `X-Example: replaced`; `X-Remove` is absent.

<a name="try-it"></a>

## Try it


```text
curl -i http://localhost:8080/headers
```
