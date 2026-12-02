<a name="request-headers"></a>

# Read a request header

Let's send a couple of headers and read them back. You'll look up **User-Agent** by name and walk through all the received fields.

<!-- tutorial-run -->

## Walk through the example

The example covers case-insensitive header-name lookup and indexed
iteration over all received header fields.

<a name="route"></a>


## Route


- `GET /headers` returns `User-Agent` separately, followed by all headers.

<a name="try-it"></a>

## Try it


```text
curl -i  -H "User-Agent: doba-example"  -H "X-Example: value"  http://localhost:8080/headers
```

## Make it yours

Change **User-Agent** to **user-agent** in the curl command. The lookup should still find it: header names are case-insensitive.
