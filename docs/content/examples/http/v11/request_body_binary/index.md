<a name="binary-request-bodies"></a>

# Echo bytes without changing them

Let's send a binary file and save the reply. You'll move bytes through a reader and raw body writer without converting them to text.

<!-- tutorial-run -->

## Make a small input file

From your second terminal at the checkout root, copy a file to use as input:

```sh
cmake -E copy docs/content/examples/http/v11/request_body_binary/index.md input.bin
```

You can use a binary file of your own instead.

## Walk through the example

The example reads decoded request bytes into a `std::byte` buffer and forwards
each produced span to a raw response body writer without text conversion.

<a name="route"></a>


## Route


- `POST /echo` returns the received bytes as `application/octet-stream`.

The reader accepts both Content-Length and chunked requests through the same
API. The raw writer preserves every byte and derives the response
`Content-Length` when it is moved into the response.

<a name="try-it"></a>

## Try it


```text
curl --data-binary @input.bin  --output echoed.bin  http://localhost:8080/echo
```

## Make it yours

Compare the input and echoed files with your usual binary comparison tool. They should match byte for byte, including any zero bytes.
