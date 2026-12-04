<a id="tcp-windows-overlapped-base"></a>

# tcp_windows_overlapped_base



**Header:** [include/transport/tcp_windows_overlapped_base.h](../../../../include/transport/tcp_windows_overlapped_base.h)

Implementation support for doba. These declarations are internal and are not part of the supported public API.

[Internal implementation](#implementation)

<a id="api"></a>

## API



<a id="implementation"></a>

## Internal implementation

**INTERNAL HEADER**

Internal base for the three native IOCP operation kinds: accept, receive and
send. Its OVERLAPPED address remains stable while the kernel owns the operation.
The worker dispatches each real completion by kind; there are no application-job
or synthetic-output operation types.

The derived operation carries the socket/context and any WSABUF needed until
completion. The worker destroys it after handling that completion, or immediately
when submission failed without posting I/O. See [worker](tcp_windows_worker.md).
