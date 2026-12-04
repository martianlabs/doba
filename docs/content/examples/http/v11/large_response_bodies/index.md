<a name="large-response-bodies"></a>

# Send a body that spills to a file

Let's build an 8192-byte reply with only a 1024-byte in-memory threshold. You'll save the result and see that spilling storage does not change the bytes sent.

<!-- tutorial-run -->

## Walk through the example

The example configures a raw body writer with a 1024-byte in-memory spill
threshold, then writes an 8192-byte response.
The 1024-byte threshold is specific to this example; the default is 128 KiB.

<a name="route"></a>


## Route


- `GET /large` returns 8192 `x` bytes as `application/octet-stream`.

When the threshold is exceeded, the writer moves its storage to a temporary
file without changing the response API.

<a name="try-it"></a>

## Try it


```text
curl --output large.bin http://localhost:8080/large
```

## Make it yours

Check that **large.bin** contains 8192 bytes. Raise the example threshold above 8192, rebuild and compare the result: the body should be unchanged.
