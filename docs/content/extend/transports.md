# Bring your own transport.

Keep the engine. Change delivery. Run an included protocol engine in memory,
without opening a network listener. HTTP demonstrates engine reuse here;
the generic server does not require HTTP types.

## Your own transport


The [custom_transport example][custom-transport] flips the experiment: it
keeps doba's HTTP/1.1 engine and supplies a tiny in-memory transport. Its
[source](../../../examples/transport/custom_transport/main.cpp) takes
the engine factory in its constructor. In *start*, it creates the engine and
wires up its output and close callbacks:

[custom-transport]: ../examples/transport/custom_transport/index.md

```cpp
connection_.reset(new ENty(create_engine_()));
connection_->set_on_send(
    [this](std::string_view head, std::string_view body,
           std::unique_ptr<common::reader> source) {
      output_->append(head);
      output_->append(body);
      if (source) source->read_all(*output_);
    });
connection_->set_on_close([this]() { close_requested_ = true; });
on_connection_();
```

The output callback appends the response head and body to the supplied
string, then drains any body reader. *start* feeds one fixed
**GET /hello** request; *stop* destroys the engine and announces the
disconnection. The caller owns the output string and keeps it alive until
the transport stops.

<a name="run-http-in-memory"></a>

## Run HTTP in memory


The HTTP server accepts the transport as its final template argument. The
example creates the output string first, then passes its address as the
transport policy:

```cpp
std::string output;
martianlabs::doba::http_server<http::request, http::response, routes_type,
                               engine_type, custom_transport>
    server(&output);
```

Run the already-built example. On Linux:

```sh
./out/build/guide/examples/transport/custom_transport/custom_transport
```

With Visual Studio on Windows:

```powershell
$build = '.\out\build\guide\examples\transport\custom_transport'
& "$build\Release\custom_transport.exe"
```

It prints an HTTP response that starts with **HTTP/1.1 200** and ends with
**hello from memory**. There is no listener or network client to start.


## Complete runnable source

This is included directly from the checked-in example during generation.

<!-- include-source: examples/transport/custom_transport/main.cpp -->

## Build the examples


From the repository root, build both demos. They use synchronous TCP or memory:

```sh
cmake -S . -B out/build/guide
cmake --build out/build/guide --config Release --target custom_protocol
cmake --build out/build/guide --config Release --target custom_transport
```

The *--config Release* option selects the configuration
for generators such as Visual Studio.


## Supply the processing model

The synchronous example closes on nonempty processing requests. It is not a
production network backend. For an in-memory adapter supplying cooperative
turns, inspect [processing turns](../examples/http/v11/processing_turns/index.md).

Define input and output ownership, reader lifetime, concurrency, scheduling,
closure, error handling and limits for your transport. Do not assume the TCP
runtime contract applies to a transport you wrote. Use the
[verification guide](verification.md) and [transport contract](../reference/transport/contracts.md).
