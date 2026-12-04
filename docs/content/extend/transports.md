# Run an engine without a socket

<a name="run-http-in-memory"></a>

Let's give an engine a different way to receive and send bytes. You'll run the included HTTP engine in memory: feed it a request, capture its reply, and never open a listener. HTTP gives us a convenient engine to reuse; a transport can work with other engines too.

<!-- tutorial-run -->

## Find the reply

The program prints an HTTP response starting with **HTTP/1.1 200** and ending with **hello from memory**. No curl needed: the example supplies its own **GET /hello** request.

## Follow the bytes

Open **examples/transport/custom_transport/main.cpp** and follow **start()**. It creates an engine from the factory, registers output and close callbacks, then delivers the request.

The send callback appends response headers and body bytes to a string. If the engine supplies a reader, the callback drains it too. The caller owns that string and keeps it alive until the transport stops.

The close callback sets **close_requested_**. The example checks that flag after delivering input; **stop()** releases the engine and announces the disconnection.

## Make it yours

Change **"hello from memory"** in the handler to a message of your own. Rebuild and run again: you should see your text at the end of the captured response.

Next, change the request path in the transport from **/hello** to **/missing**. Run it again. The same engine should now produce a **404** reply without any change to the transport's output code.

## Keep the source nearby

<details>
<summary>Open the complete transport and server</summary>

<!-- include-source: examples/transport/custom_transport/main.cpp -->

</details>

## Give waiting handlers another turn

This transport is deliberately small: it handles synchronous work and closes when an engine asks for more processing. That makes its limits easy to see. In the next tutorial, you'll supply immediate, deadline and output-drain turns so an engine can finish deferred work.

For a real integration, use the [verification checklist](verification.md) and [transport contract](../reference/transport/contracts.md) to decide who owns input, output and readers, when callbacks may run, and how shutdown works.
