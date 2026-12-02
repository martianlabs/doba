<a name="response-body-writers"></a>

# Write a reply in pieces

Let's build replies a piece at a time. You'll compare a raw writer with a chunked writer and see how moving the writer selects the response framing.

<!-- tutorial-run -->

## Walk through the example

The example builds response bodies incrementally with raw and chunked
`body_writer` instances. Writers accept text and `std::byte` spans.

<a name="routes"></a>


## Routes


- `GET /raw` writes two text parts and produces a Content-Length response.
- `GET /binary` writes a binary span through a raw writer.
- `GET /chunked` emits two chunks and the terminating chunk.

Moving a writer into the response selects the matching framing headers.
Chunked writers must be finalized with `end()` after the last write.

<a name="try-it"></a>

## Try it


```text
curl -i http://localhost:8080/raw
curl --output response.bin http://localhost:8080/binary
curl --raw -i http://localhost:8080/chunked
```

## Make it yours

Compare the headers from **/raw** and **/chunked**. Look for **Content-Length** in the first and chunked transfer encoding in the second. Keep the final **end()** call on the chunked writer.
