# Choose your response

<a name="response-body-values"></a>
<a name="routes"></a>
<a name="try-it"></a>

You've received text. Now let's send a few different things back: a string, a number, and bytes containing a zero. You'll see which **set_body()** overload fits each one.

<!-- tutorial-run -->

## Ask for a number

```sh
curl -i http://localhost:8080/integer
curl -i http://localhost:8080/floating-point
```

The bodies should be **42** and **3.140000**. Arithmetic values use **std::to_string**, so the floating-point formatting is part of this example's result.

## Try text and bytes

```sh
curl -i http://localhost:8080/text
curl --output response.bin http://localhost:8080/binary
```

The text route returns **body stored in the response buffer**. The binary route saves five bytes: **d**, **o**, **b**, **a**, and a zero byte.

Open the complete source linked above. The text handler passes a **std::string**; the response copies it. The binary handler passes a **std::string_view** with an explicit size, so the zero byte doesn't cut the body short.

Here is that part of the checked-in example:

<!-- include-source: examples/http/v11/response_body_values/main.cpp#response-bodies -->

## Make it yours

Change **42** to another integer in the source, rebuild and restart. Ask for **/integer** again and check your new value.

Want to build output a piece at a time? Try [response writers](../response_body_writers/index.md). Next on this path, you'll add behavior around your handlers with middleware.
