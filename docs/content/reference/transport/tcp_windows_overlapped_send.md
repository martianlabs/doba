<a id="tcp-windows-overlapped-send"></a>

# tcp_windows_overlapped_send



**Header:** [include/transport/tcp_windows_overlapped_send.h](../../../../include/transport/tcp_windows_overlapped_send.h)

Implementation support for doba. These declarations are internal and are not part of the supported public API.

[Internal implementation](#implementation)

<a id="api"></a>

## API



<a id="implementation"></a>

## Internal implementation

**INTERNAL HEADER**

Internal WSASend operation. It owns a shared context reference and the WSABUF
view submitted to the kernel. That context keeps the TX bytes alive; the active
batch is not moved or resized during I/O. The completion uses the submitted byte
count to validate partial progress before continuing output.

The worker destroys the operation after processing its completion. Failed
submissions with no completion release it immediately. See
[context](tcp_windows_context.md) for synchronization and closure.
