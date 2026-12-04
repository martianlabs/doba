# Read what the client asks for

<a name="query-parameters"></a>
<a name="route"></a>
<a name="try-it"></a>

Let's let the client tell us what to search for. You'll read a query parameter by name, handle a missing value, and see what happens when the same name appears twice.

<!-- tutorial-run -->

## Send a search

```sh
curl -i "http://localhost:8080/search?q=doba&page=2&q=again"
```

The response body should be:

```text
q: doba

all parameters:
q = doba
page = 2
q = again
```

The quotes keep your shell from treating **&** as a command separator.

## Follow the lookup

Open the complete source linked above. **get_query_parameter("q")** returns an optional pair: the handler checks it before reading the value. Looking up a name returns the **first** match, while the indexed loop visits every pair, including repeated names.

Here is that part of the checked-in example:

<!-- include-source: examples/http/v11/query_parameters/main.cpp#search-handler -->

## Try a missing value

```sh
curl -i http://localhost:8080/search
```

Now the first line should say **q: not provided**. Change that fallback text in the source, rebuild and restart, and try the same request again.

You can read values from a URL. Next, let's receive some text in a request body.
