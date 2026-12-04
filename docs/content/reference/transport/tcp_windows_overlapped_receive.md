<a id="tcp-windows-overlapped-receive"></a>

# tcp_windows_overlapped_receive



**Header:** [include/transport/tcp_windows_overlapped_receive.h](../../../../include/transport/tcp_windows_overlapped_receive.h)

Implementation support for doba. These declarations are internal and are not part of the supported public API.

[Internal implementation](#implementation)

<a id="api"></a>

## API



<a id="implementation"></a>

## Internal implementation

**INTERNAL HEADER**

Internal WSARecv operation. It retains its context until the one outstanding
receive completion is handled, including cancellation after socket close.
The context supplies a fixed RX block and processes the completed fresh bytes
under its connection lock. The engine owns any incomplete protocol message.

The operation is destroyed after completion, or immediately if submission failed
without posting I/O. See [context](tcp_windows_context.md).
