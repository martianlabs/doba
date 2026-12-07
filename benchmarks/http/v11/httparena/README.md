<a name="httparena-http11-benchmark-adapter"></a>
<h1>
  <a href="../../../../resources/benchmarks/http/v11/httparena/h1-httparena-http11-benchmark-adapter.svg#gh-light-mode-only">
    <img src="../../../../resources/benchmarks/http/v11/httparena/h1-httparena-http11-benchmark-adapter.svg" alt="HttpArena">
  </a>
  <a href="../../../../resources/benchmarks/http/v11/httparena/h1-httparena-http11-benchmark-adapter-dark.svg#gh-dark-mode-only">
    <img src="../../../../resources/benchmarks/http/v11/httparena/h1-httparena-http11-benchmark-adapter-dark.svg" alt="HttpArena">
  </a>
</h1>

One driver, all ten scored HTTP/1.1 profiles, plus the **pipelined** and
**static-tls** reference profiles. Plain HTTP listens on 8080; TLS listens on
8081. The delay handler is a coroutine. The others use ordinary synchronous
handlers.

The inventory was audited on **2026-12-07** against HttpArena revision
[`5a160e93418e47a1902e4bdf42763e478209ac1a`](https://github.com/MDA2AV/HttpArena/tree/5a160e93418e47a1902e4bdf42763e478209ac1a).
The source of truth is its [profile catalog](https://github.com/MDA2AV/HttpArena/blob/5a160e93418e47a1902e4bdf42763e478209ac1a/scripts/gen_leaderboard_data.py)
and [composite rules](https://github.com/MDA2AV/HttpArena/blob/5a160e93418e47a1902e4bdf42763e478209ac1a/site/content/docs/scoring/composite-score.md):

| Profile ID | HTTP/1.1 framework weight | Driver endpoint |
| --- | --- | --- |
| `baseline` | 1 | GET/POST `/baseline11` |
| `limited-conn` | 1 | GET/POST `/baseline11` |
| `async` | 1 | GET `/delay/:ms` |
| `latency-10k` | 0.5 | GET `/baseline11` |
| `latency-1m` | 0.5 | GET `/baseline11` |
| `connections-1m` | 0.5 | GET `/baseline11`, HTTP |
| `connections-1m-tls` | 0.5 | GET `/baseline11`, TLS 1.3 |
| `json-comp` | 0.5 | GET `/json/:count`, HTTP |
| `json-tls` | 0.5 | GET `/json/:count`, TLS |
| `8gbit` | 1 | POST `/echo`, TLS |
| `pipelined` | 0 (reference) | GET `/pipeline` |
| `static-tls` | 0 (reference) | GET/HEAD `/static/*`, TLS |

The ten scored profiles have a combined weight of seven. Database, HTTP/2,
HTTP/3, gRPC and WebSocket profiles have separate rankings; they do not add
points to the HTTP/1.1 composite. `connections-5m` is reference-only and
allowlisted. The retired `latency-500k-8cpu` profile is no longer subscribed.
Recheck the catalog and weights before submitting an updated entry: the local
inventory test protects this audited set, not future upstream additions.

<a name="routes-and-scope"></a>
<h2>
  <a href="../../../../resources/benchmarks/http/v11/httparena/h2-routes-and-scope.svg#gh-light-mode-only">
    <img src="../../../../resources/benchmarks/http/v11/httparena/h2-routes-and-scope.svg" alt="What it serves">
  </a>
  <a href="../../../../resources/benchmarks/http/v11/httparena/h2-routes-and-scope-dark.svg#gh-dark-mode-only">
    <img src="../../../../resources/benchmarks/http/v11/httparena/h2-routes-and-scope-dark.svg" alt="What it serves">
  </a>
</h2>

| Method | Route | Reply |
| --- | --- | --- |
| GET | `/baseline11?a=13&b=42` | The query sum: `55`. TCP and TLS. |
| GET/HEAD | `/spec` | `spec ok`, with GET headers and no body for HEAD. |
| OPTIONS | `/spec` | 200 with `Allow: GET, HEAD, POST, OPTIONS`; consumes any body. |
| POST | `/spec` | Binary echo through the ordinary body reader. |
| GET/POST | `/spec/headers` | Parsed request headers, preserving repeated fields. |
| POST | `/baseline11?a=13&b=42` | Query sum plus the decoded integer body. |
| GET | `/pipeline` | Plain text `ok`. |
| GET | `/delay/:ms` | Wait that many milliseconds, then echo the value. |
| GET | `/json/:count?m=...` | Prepare N dataset views, calculate totals, serialize JSON and negotiate gzip. TCP and TLS. |
| POST | `/echo` | Echo the decoded body through doba's reader. TCP and TLS. |
| GET | `/` | Small text response for resilience's hold/read probes. |
| GET/HEAD | `/static/*` (TLS) | Built-in file server, shared cache and precompressed files. |

The baseline parses every request. Bad integers and overflowing sums return
400; POST accepts Content-Length and chunked bodies. Nothing is precomputed.

The delay comes from the route parameter: a whole integer from 0 to 60000.
Zero stays zero; bad values return 400. Each request owns its wait and uses
`common::sleep_for`, so it doesn't block the worker. Sync and async replies
can share a pipeline and still come out in order.
See the upstream [implementation](https://http-arena.com/docs/test-profiles/h1/async/implementation/)
and [validation](https://http-arena.com/docs/test-profiles/h1/async/validation/) notes.

JSON loads typed data once using Glaze. Each request prepares views of the first
N objects, calculates totals and serializes every field afresh. Extra fields,
including nested rating fields, remain parsed values and are serialized too.
An existing `total` in the input is rejected as a reserved computed field;
overflowing totals return 400. There is no 128-item cap.
JSON/output buffers and the libdeflate compressor are reused per worker; no
serialized or compressed responses are cached. `set_body` copies the finished
bytes into the response before the scratch buffer can be reused. Compression honors
Accept-Encoding and sends Vary: Accept-Encoding. Static files use the library's
cache; the handler doesn't keep a second one.

Workers are picked automatically from hardware concurrency, Linux CPU affinity
and cgroup v1/v2 quotas, with at least one worker. Linux uses independent
SO_REUSEPORT listeners, and each connection stays with its accepting worker.
Both listeners set `max_connections` to **2,000,000** to admit the million-socket
profiles with headroom for Linux's partitioned per-worker allowance. This is a
finite admission limit, not a preallocation; the library default remains 65535.
Memory and buffering policies otherwise keep doba's defaults.

For `connections-1m` and `connections-1m-tls`, gcannon >=0.12.0 grows a
step ramp from 1,024 to one million held connections over loopback addresses
`127.0.0.1` through `127.0.0.32`. Each connection sends one request every four
seconds, so the offered rate grows with the step, reaching 250,000 requests/s
at the ceiling. Steps add 100,000 connections and measure 10-second windows
after setup and settling. The harness stops when a step cannot pass its
connection/error/p99 checks and reports the last successful step, not a
successful million by implication. It tries up to three windows per step;
the million always takes all three. Upstream runs one ramp by default
(`CONN_RAMP_RUNS=1`), independently of the ordinary `RUNS` setting.

Both listeners bind to `0.0.0.0`, and HTTPS uses the same baseline handler as
HTTP. TLS 1.3 is supported without changing the library's TLS policy. Neither
listener has an inactivity timeout that would close held connections between
requests. No ramp-specific handler or precomputed response is installed.

These profiles cap the server container at **96 GiB**, set its file-descriptor
limit, and prepare the host through the upstream harness. Reach, CPU, memory per connection, p50
and p99 all affect their scores; CPU and memory are measured over the selected
window. Partial ramps receive the upstream reach and proportional-rate factors. The client and kernel need additional host RAM.
Passing request validation does not establish one-million-connection capacity
or memory use; qualify both profiles on a suitably sized Linux host before
claiming load results. See the upstream [held-connection specification](https://github.com/MDA2AV/HttpArena/blob/5a160e93418e47a1902e4bdf42763e478209ac1a/site/content/docs/test-profiles/h1/connections/implementation.md).

| Optional override | Default |
| --- | --- |
| `WORKERS` | Automatic; an override must be positive. |
| `PORT`, `TLS_PORT` | 8080, 8081. |
| `DATASET_PATH` | `/data/dataset.json`. |
| `STATIC_DIR` | `/data/static`. |
| `TLS_CERT`, `TLS_KEY` | `/certs/server.crt`, `/certs/server.key`. |

The full driver starts both listeners. Have the data and certificates ready;
missing inputs fail startup.

<a name="build-and-run"></a>
<h2>
  <a href="../../../../resources/benchmarks/http/v11/httparena/h2-build-and-run.svg#gh-light-mode-only">
    <img src="../../../../resources/benchmarks/http/v11/httparena/h2-build-and-run.svg" alt="Build and run">
  </a>
  <a href="../../../../resources/benchmarks/http/v11/httparena/h2-build-and-run-dark.svg#gh-dark-mode-only">
    <img src="../../../../resources/benchmarks/http/v11/httparena/h2-build-and-run-dark.svg" alt="Build and run">
  </a>
</h2>

The full adapter needs C++23 (tested with GCC 13), CMake 3.20+, Ninja and
OpenSSL 3. TCP-only builds retain C++20. Glaze 9.1.0 and libdeflate 1.27 are
downloaded as commit-pinned, SHA-256-verified archives during full configuration.
Glaze is consumed as headers without running its CMake 3.31 project;
libdeflate is linked statically. These dependencies are private to the adapter.
From the repo root, in a Unix shell:

```sh
cmake -S benchmarks/http/v11/httparena -B out/httparena -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DDOBA_HTTPARENA_NATIVE=ON -DDOBA_HTTPARENA_GZIP_LEVEL=1
cmake --build out/httparena --parallel
./out/httparena/doba_httparena_http_v11
```

Standalone builds default to `DOBA_HTTPARENA_FULL=ON`. Root test builds
default to TCP-only so ordinary CI doesn't need benchmark JSON/TLS dependencies.
Set that flag to ON there to check the full adapter too.

Release adds `-O3 -DNDEBUG` for GCC/Clang (`/O2 /DNDEBUG` with MSVC).
`DOBA_HTTPARENA_NATIVE=ON` adds `-march=native` to both the driver and
libdeflate: build and run on the same CPU class. It defaults to OFF in CMake
and ON in Docker, matching HttpArena's practice of building on the measured host.
`DOBA_HTTPARENA_IPO=ON` enables Release LTO/IPO for both targets after checking
C and C++ toolchain support; it defaults to OFF pending measured comparisons.
Native CPU selection is supported with GCC/Clang; MSVC builds use it OFF.

`DOBA_HTTPARENA_GZIP_LEVEL` accepts 1 through 12 and defaults to 1, the fastest
candidate from the isolated study. It is not a claim of the best leaderboard
score. Compare levels 1, 2, 3, 4 and 6 on Scaleway using the actual `json-comp`
mix (25/40/50 objects) and both connection counts (4096/16384). Select by
upstream compression-adjusted RPS, which penalizes response size quadratically,
then repeat the full campaign. `json-tls` uses seven count/multiplier pairs
without Accept-Encoding and therefore does not compress.

The Dockerfile exposes the same three options as build arguments. Its runtime
image includes `build-info-Release.txt` and `compile_commands.json` under
`/usr/local/share/doba-httparena/`, plus the dependency licenses. Configuration
records compiler/version/options; startup records library versions and gzip level.
For offline configuration, populate `FETCHCONTENT_SOURCE_DIR_HTTPARENA_GLAZE`
and `FETCHCONTENT_SOURCE_DIR_HTTPARENA_LIBDEFLATE` with those exact revisions.

`doba_httparena_tests` checks the scored-profile inventory, real replies,
arithmetic errors, fragmented and chunked bodies, sixteen-response pipelines,
zero/different overlapping delays and mixed reply order. It also checks baseline
requests on multiple loopback addresses and reuse after five idle seconds. The
full build verifies HTTPS with TLS 1.3, randomized sums and overflow recovery.
It also verifies JSON and gzip over HTTP/HTTPS, all source fields and extensions,
empty datasets, counts above 128, mixed pipelines, encoding negotiation, total
overflow, buffer reuse and concurrent clients using an independent JSON parser.
Linux also checks workers under restricted affinity.
These are correctness checks. Use HttpArena's runner and `validate.sh` for
its full validation and timed workloads.

When preparing an upstream submission, copy the driver, CMake file, Dockerfile
and metadata into `frameworks/doba` of the audited HttpArena checkout and run:

```sh
bash scripts/validate.sh doba
```

That validation includes HTTP probes on `127.0.0.2` and `127.0.0.160`, plus
TLS 1.3 probes on `127.0.0.2` and `127.0.0.32`. The separately scheduled load
runs must retain the full fleet and record errors, achieved rate and memory.

The entry also opts into HTTP/1.1 protocol compliance (`"spec": ["h1"]`)
and resilience (`"resilience": true`). These publish separate quality results;
neither changes the throughput composite. `/spec` uses the same HTTP policies,
parser, router and body APIs as the measured routes. No special-case parsing or
validation is installed for the probe. HTTP/1.1 compliance runs on port 8080;
upstream does not require `/spec` on the HTTPS listener at 8081.

After building the image, run the official quality suites in the HttpArena
checkout:

```sh
SPEC_SKIP_BUILD=1 bash scripts/spec.sh doba
RES_SKIP_BUILD=1 bash scripts/resilience.sh doba
```

The resilience runner creates a fresh resource-limited container for each
attack. It applies the host governor and socket tuning unless SKIP_TUNE=true;
those upstream settings persist until reboot and are not restored by that
script. Use an isolated host with no other workloads. A smaller local smoke run
can set `RES_MEM`, `RES_DURATION`, `RES_CONNS`, `RES_DECOMP_CONNS` and
`RES_TLS_CONNS`, but its results are not comparable to the official host.
The runner must see the Docker host's cgroups to record peak memory and CPU;
a Docker Desktop client running in another WSL distribution may not see them.
Check the memory-source diagnostics and measured memory before interpreting a
report. No-endpoint, skipped and runner errors are not successful tests.

This driver does not expose a `/parse` endpoint for application-level JSON,
form, multipart or request-decompression attacks. Those attacks are reported
as `no-endpoint`, not passed; incoming body parsing is not a feature provided
by this benchmark adapter. HTTP framing and body-limit attacks use the real
plaintext `/echo` handler. HTTP/2 and WebSocket attacks do not apply to this
HTTP/1.1-only entry. See upstream [compliance](https://github.com/MDA2AV/HttpArena/blob/5a160e93418e47a1902e4bdf42763e478209ac1a/site/content/docs/test-profiles/compliance/implementation.md)
and [resilience](https://github.com/MDA2AV/HttpArena/blob/5a160e93418e47a1902e4bdf42763e478209ac1a/site/content/docs/test-profiles/resilience/running.md)
for the contracts and result interpretation.

Local qualification on **2026-11-28**, with the updated driver built against
`v0.1.0` and historical HttpArena revision
`ce84005090fa98eedb8f6cc03aebad6a295d4340`: `validate.sh` passed **85/85**
checks. The official Spec runner, using Http11Probe `d50d818`, reported
**156/159** scored checks passed, with 11 warnings. Its remaining findings were:

| Probe ID | Observed behavior |
| --- | --- |
| `COMP-HOST-EMPTY-VALUE` | Empty Host accepted with 200. |
| `COMP-HTTP10-DEFAULT-CLOSE` | HTTP/1.0 rejected with 400 and connection closed. |
| `MAL-LONG-METHOD` | A 100 KB method rejected with 431 and connection closed. |

These results describe existing parser behavior, not missing `/spec` handlers.
The latter two match the library's HTTP/1.1-only and request-head-budget
contracts. Resolving or disputing a probe finding needs a separate protocol
review; the driver does not bypass the parser or change its limits to improve
the Spec percentage. Local results are not published HttpArena results.

The same local qualification ran all 29 resilience attacks selected for this
HTTP/1.1 + TLS entry: **23/23 applicable attacks survived**, with **six
`no-endpoint` results** for the `/parse` attacks listed above. No measured
attack crashed, hung or OOM-killed the server. This was a reduced smoke run:
1 GiB server cap, CPUs 0-1 for the server and 2-7 for the client, up to 8 seconds
per attack, 256 held connections and 32 parser/TLS clients. Payload counts were
also reduced. It is not evidence for the official host's default attack sizes
or for the million-connection profiles.

On Docker Desktop the local runner adapted only its metric readers to read
`memory.current`, `memory.peak` and `cpu.stat` via `docker exec` inside the
test container's cgroup namespace; the attack implementations and verdict
classifier were unchanged. The highest recorded server peak was 138 MiB under
`pipelining-flood`. That value applies only to this smoke configuration.

For Docker, put the data and certificates under `./data` and `./certs` and set
`DOBA_REF` to a published tag or commit containing middleware support:

```sh
docker build --build-arg DOBA_REF="$DOBA_REF" --tag doba-httparena-http-v11 benchmarks/http/v11/httparena
docker run --rm --publish 8080:8080 --publish 8081:8081 \
  --mount type=bind,src="$PWD/data",dst=/data,readonly \
  --mount type=bind,src="$PWD/certs",dst=/certs,readonly doba-httparena-http-v11
```

Docker requires an explicit `DOBA_REF` and fetches it from GitHub. The reference
must exist before building the image. Local library edits need the local build
above; `v0.1.0` does not include the middleware API required by this adapter.

For a published benchmark, take the adapter files from the same tag as the
library: Docker copies `main.cpp` and `CMakeLists.txt` from your build context.

<a name="historical-local-reference-against-spliffy"></a>
<h2>
  <a href="../../../../resources/benchmarks/http/v11/httparena/h2-historical-local-reference-against-spliffy.svg#gh-light-mode-only">
    <img src="../../../../resources/benchmarks/http/v11/httparena/h2-historical-local-reference-against-spliffy.svg" alt="Older local runs">
  </a>
  <a href="../../../../resources/benchmarks/http/v11/httparena/h2-historical-local-reference-against-spliffy-dark.svg#gh-dark-mode-only">
    <img src="../../../../resources/benchmarks/http/v11/httparena/h2-historical-local-reference-against-spliffy-dark.svg" alt="Older local runs">
  </a>
</h2>

The `out/async-processing/block-2/` archive records a paired comparison with
Spliffy 1.7.0. These are local measurements, not HttpArena leaderboard scores.
The saved runners may expect the earlier three-profile driver; they aren't the
current CI tools. Use their saved dependencies and manifests when reproducing them.

| Setting | Linux / WSL | Windows |
| --- | --- | --- |
| Workers per server | 4 | 1 |
| Server CPUs | 0,2,4,6 | 0 |
| Connections | 4096 | 1024 |
| Generator threads | 4 | 8 |
| Generator CPUs | 8,10,12,14 | 4-15 |
| Observer CPU | 15 | 2 |
| Generator | gcannon 0.6.1 | autocannon 8.0.0 |
| Node for Spliffy | 26.13.0 | 24.16.0 |

Each run warms the admitted sockets for 5 seconds. Baseline then measures
10 seconds at depth one; pipelined measures 15 seconds at depth sixteen, in
batches rather than a sliding window. Baseline rotates GET, Content-Length
POST and chunked POST; pipelined uses `/pipeline`.

Both servers get the same workers and CPU affinity, with separate generator
cores, and run in turn. Validate bodies before measuring. Failed admission,
socket errors, timeouts, reconnects or bad replies reject a trial. Windows
also rejects warmup errors; Linux resets those counters after warmup.

Run three alternating repetitions. Keep the median-throughput run's own
latency, CPU and memory numbers, plus the spread across runs. CPU/peak RSS
include warmup; throughput/latency don't. Summed RSS can count shared pages
twice, and different platforms' resource numbers aren't directly comparable.
The old notes warn of up to 10% variation on that WSL setup.

The archive keeps patched generators, templates, original files, binaries and
raw output, and refuses to overwrite results. Spliffy uses its original
baseline/pipeline handlers, including a declarative pipeline reply; doba uses
its normal parser and handler. That difference is part of the comparison.
The saved pre-async `original` build uses the same compiler and Release flags.

The older transport-rewrite runs in `out/transport-linux/minimal/` are a
separate comparison. Keep their numbers separate too.

<a name="middleware-completeness"></a>
<h2>
  <a href="../../../../resources/benchmarks/http/v11/httparena/h2-middleware-completeness.svg#gh-light-mode-only">
    <img src="../../../../resources/benchmarks/http/v11/httparena/h2-middleware-completeness.svg" alt="Middleware completeness">
  </a>
  <a href="../../../../resources/benchmarks/http/v11/httparena/h2-middleware-completeness-dark.svg#gh-dark-mode-only">
    <img src="../../../../resources/benchmarks/http/v11/httparena/h2-middleware-completeness-dark.svg" alt="Middleware completeness">
  </a>
</h2>

This adapter uses doba's HTTP server and router, which expose statically composed
global and route middleware. Its metadata declares all four completeness axes.
No artificial middleware is installed in measured handlers: HttpArena assesses
this axis from the available API. See the
[middleware reference](../../../../docs/content/reference/protocol/http/common/middleware_chain.md).
The declaration remains subject to upstream review.

Set `DOBA_REF` to the published tag or immutable commit containing middleware
before building the Docker image. There is no default reference. The adapter
rejects include trees without the middleware header: `v0.1.0` cannot substantiate
the new completeness declaration. Publish the matching library revision before
submitting this adapter upstream.
Before that submission, pin the Dockerfile's default `DOBA_REF` to the published
immutable revision and verify a build without arguments; HttpArena does not pass
a doba-specific ref. The current explicit-ref requirement is a development guard.
