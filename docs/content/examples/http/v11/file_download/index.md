<a name="file-download"></a>

# Send a file as a download

Let's serve this tutorial's Markdown as a download. You'll open a file for each request and pass its reader to the response without loading it into a writer.

<!-- tutorial-run -->

## Walk through the example

The example opens one configured file for each `GET /download` request.
It moves the file handle into `common::reader` and passes its exact size to
`response::set_body(reader&&, length)`. Doba sends the file without loading
it into a response writer.

<a name="try-it"></a>


## Try it


Run `file_download` with a root directory and a relative file path:

```sh
file_download docs/content/examples/http/v11/file_download index.md
curl -i http://localhost:8080/download
```

The response is `200 OK`, has a `Content-Length` matching the file size,
and contains this page's Markdown source. If the file is missing, the route returns `404`.

Linux supports independent SO_REUSEPORT workers; 0 selects one worker.
This example uses synchronous handlers and TCP prefix/source. The same engine
supports cooperative handlers; see [async_routes](../async_routes/index.md).
For TLS use `https_server<>` and account for its finite source budget.

The HTTP engine accepts pipelined requests behind a download and retains their
responses in order. It emits later responses after the reader drains; it never
submits later nonempty output against a pending transport reader. TCP reads
bounded blocks and owns the reader through its final socket batch. TLS consumes
the reader synchronously within its finite plaintext/ciphertext batch limits.

## Make it yours

Save **/download** with **curl --output tutorial.md http://localhost:8080/download**. Compare it with **docs/content/examples/http/v11/file_download/index.md**: they should contain the same Markdown.
