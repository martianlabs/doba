# Teach the server a new conversation

<a name="run-it-over-tcp"></a>

Let's make a tiny protocol: send a line, get **echo:** and that line back. You'll keep TCP and write the engine that decides what the bytes mean. You can start here without doing the HTTP tutorials.

<!-- tutorial-run -->

## Send your first line

On Linux, if you have **netcat**, connect from your second terminal:

```sh
nc localhost 8080
```

Type **hello**, then press Enter. You should get **echo: hello**. Leave the client open and send another line; the same connection can carry more than one message.

On Windows, try this in PowerShell instead. It sends one line, reads one reply and closes the client:

```powershell
$client = [System.Net.Sockets.TcpClient]::new('localhost', 8080)
try {
  $stream = $client.GetStream()
  $writer = [System.IO.StreamWriter]::new($stream)
  $writer.NewLine = "`n"
  $writer.WriteLine('hello')
  $writer.Flush()
  $reader = [System.IO.StreamReader]::new($stream)
  $reader.ReadLine()
} finally {
  $client.Dispose()
}
```

## Follow a line through the engine

Open **examples/protocol/custom_protocol/main.cpp**. Start with **on_bytes_received**: it looks for a newline, saves unfinished input in **input_**, and sends a completed line through **on_send_**.

A TCP read doesn't necessarily contain a whole message. The string lets a line survive across reads. The example caps each line at **4096 bytes**, including the newline, and requests a close if it grows beyond that.

Now look at **compose-server** near the bottom. The factory makes an engine for each connection; the generic server pairs it with TCP. The engine's **on_processing_turn** returns an empty result because this little conversation has no deferred work.

## Make it yours

Change the **"echo: "** prefix to **"you said: "**. Stop the server, rebuild, restart and send **hello** again. Your client should now receive **you said: hello**.

Then try a client that sends the text and its newline separately. There should be no reply until the newline arrives. That's why the engine keeps unfinished input instead of borrowing the transport's buffer.

## Keep the source nearby

This is the actual example, included from the repository when the docs are built:

<details>
<summary>Open the complete engine and server</summary>

<!-- include-source: examples/protocol/custom_protocol/main.cpp -->

</details>

Before extending it further, use the [verification checklist](verification.md) and the [protocol contract](../reference/protocol/contracts.md). The factory must return a fresh engine by value and be callable as const. TCP workers can call it concurrently, so protect any shared state you capture.

Next, you'll keep this kind of line-based conversation and encrypt its delivery with TLS.
