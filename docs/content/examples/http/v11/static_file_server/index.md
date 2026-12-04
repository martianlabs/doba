<a name="static-file-server"></a>

# Serve a folder of files

Let's mount a folder at **/assets/** and **/downloads/**. You'll fetch a file, inspect its headers and ask for just a range of its bytes.

<!-- tutorial-run -->

## Fetch your first file

```sh
curl -i http://localhost:8080/assets/hello.txt
curl -I http://localhost:8080/assets/hello.txt
curl -i -H "Range: bytes=0-4" http://localhost:8080/assets/hello.txt
```

The first request should return **200** and the file contents. HEAD returns its headers without a body. The range request returns **206** and the first five bytes.

<details>
<summary>Explore caching, validators and file policies</summary>

The [source](../../../../../../examples/http/v11/static_file_server/main.cpp) mounts one directory twice: **/assets/** uses an opt-in
small-file cache and **/downloads/** keeps direct file reads. The cache is doba's
protocol-independent [common::cache](../../../common/cache/index.md), specialized
for immutable file representations. See the
[controller reference](../../../../reference/protocol/http/v11/static_file_server.md)
for every option.

Build the **static_file_server** target, then run from the repository root:

```console
static_file_server examples/http/v11/static_file_server/public
```

An optional port follows the root. Add **--no-cache** before the port to disable
the asset cache for comparison:

```console
static_file_server examples/http/v11/static_file_server/public --no-cache 8081
```

```console
curl -i http://localhost:8080/assets/hello.txt
curl -I http://localhost:8080/assets/hello.txt
curl -i -H "Range: bytes=0-4" http://localhost:8080/assets/hello.txt
curl -i -H 'If-None-Match: "paste-the-returned-etag"' http://localhost:8080/assets/hello.txt
curl --path-as-is -i http://localhost:8080/assets/../hello.txt
```

GET and HEAD share file length and validators. Cached snapshots have strong
SHA-256 ETags; direct streams have weak metadata ETags. Both emit Last-Modified
and, by default, Cache-Control: no-cache. That HTTP policy allows revalidation;
the internal cache has no TTL. Every cache
hit compares file identity, device, size, modification/change timestamps, flags
and link count. Equal attributes reuse cached bytes without rereading the file.
No subscriptions or background callbacks are used.

The example enables precompressed asset negotiation. Publish **hello.txt.br** or
**hello.txt.gz** alongside the original and request the corresponding encoding.
Variants have their own validators and include Vary: Accept-Encoding. doba does
not create compressed files or verify their decoded contents.

The default cache holds up to 1024 entries and 512 MiB of declared resident cost,
with at most 16 concurrent cache loads. Files above 1 MiB, or exceeding the
resident budget individually, use direct streaming. A request coinciding with an
active same-key load or exhausted load slots also streams directly. Successful
loads evict LRU entries to fit the resident limits.

To invalidate explicitly, retain the supplied cache and call clear(); controller
invalidate(relative) also removes a filename and its compressed siblings.
Invalidation prevents an older load from publishing, without revoking bytes
already retained by a response. Those evicted snapshots and loads in progress
do not count toward the resident budget. Declared cost excludes keys,
allocator/control-block overhead and excess string capacity; it is not a
process RSS limit.

Publish complete files by atomic replacement. Attributes are checked before and
after a load and when adopting a concurrently cached value. In-flight responses
retain their old snapshots. Missing compressed variants use confined attribute probes and are never cached;
new variants are discovered on subsequent requests.
Remote metadata caching or a write preserving all observed attributes can hide a
change; filesystem semantics still apply. Direct streams own a handle, not a
snapshot: concurrent writes can alter bytes, growth is ignored, and premature EOF
closes the connection.
Reads and cold loads remain synchronous. The existing transport buffers and send
algorithm are unchanged.

Only regular files are served. Missing files/directories return 404. Traversal,
links, Windows reparse points, hidden components and configured exclusions return
403; other I/O failures before sending return 500. Paths are decoded once.
Literal/parameterized routes retain precedence; other methods use 405 and Allow.

Simple byte ranges return 206 or 416. Multiple ranges are ignored. If-Range accepts
strong tags; dates and weak tags get the full response. Index files, directory
redirects, SPA fallback, MIME overrides and exclusions are separate policy options;
navigation options are disabled by default and no directory listing is provided.

The current [HttpArena adapter](../../../../../../benchmarks/http/v11/httparena/README.md)
measures baseline and pipelined TCP traffic. It does not provide a static-tls
profile. Published benchmark campaigns are separate measurement records.

</details>

## Make it yours

Request **http://localhost:8080/downloads/hello.txt** too. Compare its body with the asset route. The example uses cached snapshots for assets and direct file reads for downloads.
