# Bring your own protocol.

Keep TCP. Replace the conversation. Compose a line-based engine with an included
transport through the generic server. No HTTP routing is required.

## Your own protocol


The [custom_protocol example](../examples/protocol/custom_protocol/index.md)
speaks a tiny line-based language. Send a line, get that line back with
**echo:** in front. Its
[source](../../../examples/protocol/custom_protocol/main.cpp) defines one
engine per connection. It stores both callbacks and requests a close if a
line exceeds its 4096-byte limit, including the newline:

```cpp
struct policies_type {};

void set_on_send(protocol::send_delegate output) {
  on_send_ = std::move(output);
}
void set_on_close(std::function<void()> close) {
  on_close_ = std::move(close);
}
```

The input method keeps unfinished lines in engine-owned storage and checks
the limit before appending each piece:

```cpp
protocol::processing_result on_bytes_received(std::string_view input) {
  while (!input.empty()) {
    const auto end = input.find('\n');
    const auto size = end == std::string_view::npos ? input.size() : end + 1;
    if (size > kMaximumLineSize - input_.size()) {
      on_close_();
      return {};
    }
    input_.append(input.substr(0, size));
    input.remove_prefix(size);
    if (end != std::string_view::npos) {
      on_send_("echo: ", input_, nullptr);
      input_.clear();
    }
  }
  return {};
}

protocol::processing_result on_processing_turn(bool) {
  return {};
}
```

Here `kMaximumLineSize` is 4096 and `input_` is a std::string member.
Incomplete lines remain in that
string. The transport delivers only fresh bytes, and may overwrite its
receive buffer as soon as the callback returns. The line limit is independent
of the transport receive buffer size.

<a name="run-it-over-tcp"></a>

## Run it over TCP


TCP needs a fresh engine for each connection, so the example gives the
[core server](../reference/server.md) a factory and a concrete TCP transport.
No HTTP server is involved:

```cpp
auto create_engine = []() { return custom_protocol{}; };
using transport_type = transport::tcp<custom_protocol,
                                      decltype(create_engine)>;
martianlabs::doba::server<custom_protocol, transport_type> server(
    {.ip = "0.0.0.0", .port = "8080"}, create_engine);
```

The example starts the server, waits for a stop signal, and then stops it.
On Linux with a single-configuration generator, run:

```sh
./out/build/guide/examples/protocol/custom_protocol/custom_protocol
```

With Visual Studio on Windows, run:

```powershell
$build = '.\out\build\guide\examples\protocol\custom_protocol'
& "$build\Release\custom_protocol.exe"
```

Send **hello** followed by a newline from a TCP client to **localhost:8080**.
You should receive **echo: hello** followed by a newline. Stop the server
with Ctrl+C when you're done.


## Complete runnable source

This is included directly from the checked-in example during generation.

<!-- include-source: examples/protocol/custom_protocol/main.cpp -->

## Build the examples


From the repository root, build both demos. They use synchronous TCP or memory:

```sh
cmake -S . -B out/build/guide
cmake --build out/build/guide --config Release --target custom_protocol
cmake --build out/build/guide --config Release --target custom_transport
```

The *--config Release* option selects the configuration
for generators such as Visual Studio.


## Verify your engine

The engine factory must be callable as const and return a fresh engine by value.
Native workers can invoke it concurrently; protect captured shared state.
Retain incomplete input in owned storage. Both input and processing entry points
return processing_result, which describes future work rather than RX consumption.

Read the [runtime verification guide](verification.md) and
[protocol contract](../reference/protocol/contracts.md) before extending this demo.
