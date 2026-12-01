<a name="backlog"></a>

# Backlog


Source of truth for doba's outstanding implementation, verification, and
contract decisions. Identifiers remain stable when entries are removed;
numbering does not express priority or implementation order.

An outstanding item does not imply that its design has been decided.
Open decisions and deferred scope are stated explicitly. Priorities without
a selected value are marked "Not set".

<a name="contents"></a>

## Contents


- [Release target](#release-target)
- [Inventory](#inventory)
- [Operational hardening](#operational-hardening)
- [Bugs](#bugs)
- [Product and convenience](#product-and-convenience)
- [Quality and validation](#quality-and-validation)
- [Release engineering](#release-engineering)
- [C++ maintainability](#c-maintainability)
- [Beyond the first release](#beyond-the-first-release)

<a name="release-target"></a>

## Release target


The planned first delivery is `0.1.0-beta1`, a beta for controlled
deployments. There is currently no release candidate. The current Linux and
Windows transports provide TCP, prefix/source and generic processing turns.
The optional TLS class reuses TCP with its own encryption buffers, finite source
budget and forwarding of cooperative engine turns.
Application execution, inactivity timers and pressure/resume are outside the
transport contract. Use the current contracts and qualification evidence.
RE1 is the remaining open release gate. GZIP is future product work.

**Next release work.** Qualify the exact publication revision and complete RE1
when publication is planned. Keep the operational regression tests passing;
optional product features do not delay that qualification.

**Exit criteria.**

- Verify C2/C3/C7 with focused unit and real-socket tests on
  Windows and Linux where applicable. Include slow clients, ordering,
  resource release, and cancellation where relevant.
- Pass the compiler/configuration matrix, strict warnings, sanitizers,
  minimum CMake, and isolated package and source consumers on the exact
  release revision.
- Publish minimum usage preconditions, deployment limitations, release notes,
  an available vulnerability-reporting channel, and a consistent
  `v0.1.0-beta1` prerelease.

Future work does not block this beta. Adding another release gate requires
an explicit scope decision supported by evidence.

<a name="inventory"></a>

## Inventory


17 open items across seven active categories: one release gate and sixteen
future items. Three operational items describe the current contracts below. Previously closed and archived identifiers remain in
Git history. "Verification pending" requires a run on the relevant revision.

QA2's initial fuzzing delivery is complete: HTTP and chunked harnesses,
corpus, sanitizers, CI budgets and reproduction evidence are in
[tests/fuzz](../../../tests/fuzz/README.md). Broader targets or longer recurring
campaigns need separate scope. P3 is implemented as statically composed HTTP
middleware; see the middleware reference and its tests. P2 is outside library scope: applications
handle logging, and doba provides no logger.

Native runners use repository C++ and CMake; TLS interoperability and example
checks use independent C++ clients. All test, corpus, mutation, coverage and
campaign logic must be C++; no scripting runtime is a project dependency.

| Category | Identifiers | Release | Future work | Complete | Total |
| --- | --- | --- | --- | --- | --- |
| Operational hardening | C1-C3, C7 | 0 | 1 | 3 | 4 |
| Bugs | B13 | 0 | 1 | 0 | 1 |
| Product and convenience | F2, P4-P8 | 0 | 6 | 0 | 6 |
| Quality and validation | QA1, QA6 | 0 | 2 | 0 | 2 |
| Release engineering | RE1 | 1 | 0 | 0 | 1 |
| C++ maintainability | DT1-DT3 | 0 | 2 | 1 | 3 |
| Beyond the first release | F3-F5, F7 | 0 | 4 | 0 | 4 |
| **Total** | | **1** | **16** | **4** | **21** |

| Item | Category | Status | Priority | Target |
| --- | --- | --- | --- | --- |
| [C1](#c1-single-inactivity-timeout) | Hardening | Not implemented | Not set | Future work |
| [C2](#c2-effective-per-request-limits) | Hardening | Complete | Release gate met | 0.1.0-beta1 |
| [C3](#c3-global-active-connection-limit) | Hardening | Complete | Release gate met | 0.1.0-beta1 |
| [C7](#c7-pending-response-and-work-budget) | Hardening | Complete | Release gate met | 0.1.0-beta1 |
| [B13](#b13-signed-overflow-in-the-httparena-adapter) | Benchmark regression | Fix implemented; boundary coverage pending | Medium | Future work |
| [F2](#f2-compression-and-gzip) | Product | Design and implementation pending | Not set | Future work |
| [P4](#p4-form-parsing) | Product | Pending | Not set | Future work |
| [P5](#p5-automatic-conditionals-and-ranges) | Product | Deferred | Not set | Future work |
| [P6](#p6-output-trailers) | Product | Deferred | Not set | Future work |
| [P7](#p7-automatic-resource-options) | Product | Deferred | Not set | Future work |
| [P8](#p8-429-response-construction) | Product | Pending | Low | Future work |
| [QA1](#qa1-exhaustive-compliance-suite) | QA | Pending | Not set | Future work |
| [QA6](#qa6-external-compliance-automation) | QA | Deferred | Not set | Future work |
| [RE1](#re1-release-governance-and-traceability) | Release | Partial; publication work deferred until planned | Release gate | 0.1.0-beta1 |
| [DT1](#dt1-platformh-dependencies-and-global-effects) | C++ | Pending | Medium | Future work |
| [DT2](#dt2-indexed-getter-contract) | C++ | Documented | Not applicable | Current contract |
| [DT3](#dt3-response-framing-and-capacity-contract) | C++ | Decision pending | Medium | Future work |
| [F3](#f3-progressive-streaming-and-sse) | Future | Deferred | Not set | Future work |
| [F4](#f4-ordered-upgrade-barrier) | Future | Deferred | Not set | Future work |
| [F5](#f5-websockets) | Future | Deferred | Not set | Future work |
| [F7](#f7-shutdown-with-draining) | Future | Deferred | Not set | Future work |

<a name="operational-hardening"></a>

## Operational hardening


These entries refer only to the current [TCP contract](../reference/transport/tcp.md#runtime-contract)
and separate [TLS contract](../reference/transport/tls.md). Future features
require an explicit scope decision. Exact release qualification remains in RE1.

<a name="c1-single-inactivity-timeout"></a>

### C1: Single inactivity timeout


**Status.** Not implemented; future scope only.

TCP and TLS do not impose inactivity, handshake or shutdown deadlines. TLS
handshakes consume the ordinary connection admission allowance. Adding a timer
service requires a separate design decision and is not a release gate.

<a name="c2-effective-per-request-limits"></a>

### C2: Effective per-request limits


**Status.** Complete for the beta's operational scope.

HTTP policies bound request heads, decoded body size, query pairs, chunk
extensions and trailers. A valid head exactly at its budget is accepted;
exhausting an incomplete or excessive head produces 431. Syntax errors within
the budget retain 400, and excessive bodies retain 413.

Head parsing receives a view capped before target and field parsing, and
incomplete-head retention is bounded by the same budget. A small head followed
by a large body or pipeline is not mistaken for an excessive head. Unit and
configured-server tests cover exact boundaries, fragmentation, oversized receive
blocks, cumulative chunked bodies, disabled limits and early Content-Length
rejection. The explicit parser slice and residual-size bounds establish the
work/storage invariant; no performance benchmark is claimed.

Separate field count, per-field size and target-size knobs remain optional
future granularity, outside this beta gate.

<a name="c3-global-active-connection-limit"></a>

### C3: Global active connection limit


**Status.** Implemented through the current TCP admission contract.

`max_connections` defaults to 65535; zero disables admission limiting. Linux
partitions a finite allowance among independent SO_REUSEPORT workers. Windows
shares reservations through real I/O completion and context release. Each
platform keeps its documented startup, rejection, stop and recovery semantics.

TLS reuses these rules unchanged, including admission during negotiation.
Tests cover native TCP reservations and a TLS connection held at the limit,
followed by rejection and recovery. No application work credit is retained by
these transports, and admission does not provide an RSS bound.

<a name="c7-pending-response-and-work-budget"></a>

### C7: Pending response and work budget


**Status.** Implemented for the current synchronous transport scope.

TCP bounds active and accumulated inline bytes with `max_buffered_send_bytes`
and permits one terminal reader. TLS consumes that reader synchronously and
counts its bytes, prefix and body toward a plaintext batch budget. TLS has a
separate ciphertext budget including record and handshake overhead.

HTTP's independent `max_pending_requests` and `max_pending_response_bytes`
remain engine policies. They do not create a transport executor or a
pressure/resume service. There are no configurable queues of readers or
transport work items.

Tests cover exact and excessive output, partial sends, source ownership,
failed sources, slow peers, connection isolation and teardown. String capacity,
source-owned storage and OpenSSL allocations are separate from logical byte
budgets. See the TCP and TLS policy references for platform-specific semantics.

<a name="bugs"></a>

## Bugs


B13 tracks remaining regression coverage for an implemented adapter fix.
Closed fixes remain in Git history.

<a name="b13-signed-overflow-in-the-httparena-adapter"></a>

### B13: Signed overflow in the HttpArena adapter


**Status.** Overflow checks are implemented in the adapter. Boundary coverage
still needs expansion before this item is closed.

**Implemented.** `read_query_sum()` and the POST handler use `checked_add()`
before adding parsed `int64_t` values. Invalid sums return 400. The current
wire tests cover positive and negative query overflow and positive body-sum
overflow, plus ordinary inputs.

**Close when.** Add negative body-sum overflow and representable upper/lower
boundary cases for both additions. Verify the adapter with UBSan on the
qualified revision.

<a name="product-and-convenience"></a>

## Product and convenience


F2 and P4-P8 are future work, outside the first beta. P2 is outside library
scope; P3 is covered by statically composed HTTP middleware.

<a name="f2-compression-and-gzip"></a>

### F2: Compression and GZIP


**Status.** Design and implementation pending; future product work.
Parsing Accept-Encoding or Content-Encoding does not implement compression.
The benchmark's zlib handler is adapter-specific; the library has no automatic
response-compression API.
This feature does not block resource hardening or the first beta.

**Scope.** Add GZIP response compression with `Accept-Encoding` selection,
`Content-Encoding`, and consistent `Vary`. Select the implementation and
API under the project's dependency policy. Other formats are outside scope.

**Close when.** Unit and real-socket tests on Windows and Linux verify
negotiation, identity responses, framing, and decoded empty, binary, and
large bodies.

<a name="p2-access-logging"></a>

### P2: Access logging


**Status.** Archived, outside library scope. doba provides neither a logger
nor a dedicated request access-log hook. Applications handle their own output.

Logging is not an implementation item for the current library.

<a name="p4-form-parsing"></a>

### P4: Form parsing


**Status.** Future product work. Form parsing is absent.

**Scope to decide.** Treat `application/x-www-form-urlencoded` and
`multipart/form-data` separately. Define repeated fields, binary payloads,
errors, and limits without assuming query-string semantics.

**Close when selected.** Test valid and malformed input, encoding,
empty and repeated fields, resource limits, and fragmented multipart
boundaries. Coordinate budgets with C2.

<a name="p5-automatic-conditionals-and-ranges"></a>

### P5: Automatic conditionals and ranges


**Status.** General response helpers remain deferred. The existing
`static_file_server` already supplies entity tags, date validators,
precondition handling and single byte ranges for GET. Its policies can disable
ranges; HEAD describes the complete representation. See the
[current static-file contract](../reference/protocol/http/v11/static_file_server.md).

**Scope to decide.** Add optional helpers using application-supplied
representation metadata. Preserve wildcard conditions and the option to
ignore Range and serve a normal GET.

**Close when selected.** Define metadata ownership and precondition order;
test added validators and any supported selected or unsatisfied ranges
(RFC 9110 S13.2 and S14).

<a name="p6-output-trailers"></a>

### P6: Output trailers


**Status.** Deferred future work. `response` has no output-trailer API.

**Scope to decide.** Support trailers only with compatible framing, field
validation, and consistent body finalization.

**Close when selected.** Verify complete wire output, terminator, field
restrictions, and unchanged output without trailers (RFC 9110 S6.5).

<a name="p7-automatic-resource-options"></a>

### P7: Automatic resource OPTIONS


**Status.** Deferred future work. `OPTIONS *` is automatic; resource
OPTIONS handlers can be registered explicitly.

**Scope to decide.** Reuse router `Allow` calculation for an optional
automatic resource response.

**Close when selected.** Preserve route precedence and define how an
explicit handler wins. Test existing and missing resources.

<a name="p8-429-response-construction"></a>

### P8: 429 response construction


**Status.** Future product work. Named response status methods omit 429,
and applications cannot call the general status setter.

**Scope.** Prefer the smallest factory consistent with existing methods.
A generic status API and built-in rate limiting are separate decisions.

**Close when selected.** Verify the 429 status line, optional application-set
Retry-After, framing, and HEAD behavior without changing other factories.

<a name="quality-and-validation"></a>

## Quality and validation


QA1 and QA6 are future work; QA2's initial delivery is complete. Existing
CI gates and focused regressions for response closure and C1/C2/C3/C7
remain required for `0.1.0-beta1`.

<a name="qa1-exhaustive-compliance-suite"></a>

### QA1: Exhaustive compliance suite


**Status.** Existing unit and integration coverage is extensive; the
focused evidence gaps below remain future work, not a beta gate.

**Bounded scope.** This entry tracks those concrete gaps, not an open-ended
promise of exhaustive compliance. Recent concurrency, resilience and
mutation tests do not automatically close them.

**Open evidence gaps.** Force a collision with an actual spill filename;
prove one client's send remains pending while another is served and test the
`send_all` deadline; reproduce the available-port release/bind race; and
exercise a genuinely pending connect timeout.

**Close when selected.** Trace each added boundary test to an RFC rule or
project contract and verify both transports where applicable. Reuse focused
C2/C7 tests without delaying their release work.

<a name="qa6-external-compliance-automation"></a>

### QA6: External compliance automation


**Status.** Deferred future QA work. h1spec and Http11Probe are currently
run manually.

**Close when selected.** Automate the versioned adapters in a pinned
environment, distinguish runner failures from protocol failures, and retain
logs and revisions. Coordinate with QA1.

<a name="release-engineering"></a>

## Release engineering


<a name="re1-release-governance-and-traceability"></a>

### RE1: Release governance and traceability


**Status.** Partially implemented; release gate when publication of
`0.1.0-beta1` is planned. There is currently no candidate to qualify.

**Already implemented.** CI covers compiler/configuration builds, Release
tests, TLS, sanitizers, minimum CMake, isolated package/source consumers,
test inventories and retained diagnostics. Fuzzing, resilience and mutation
detection are also integrated. Usage guides and API reference pages exist.

**Remaining scope.** Review concrete usage preconditions and deployment
limitations in the existing documentation, especially indexed getter
preconditions and manual response framing. Before publication, complete
release notes, an available vulnerability-reporting channel and coherent
versioning/prerelease publication. The workflow still derives only
vMAJOR.MINOR.PATCH and does not pass --prerelease. The full contribution
guide remains future work.

**Close when publication is planned.** C1/C2/C3/C7 pass focused tests; the exact release
revision passes CI and CMake consumer checks. Document indexed-getter and
view lifetimes, response framing and capacity, transport lifecycle, IPv4-only
scope, TLS configuration, and known limitations, including absent built-in
GZIP compression. Align the tested
content, notes, and `v0.1.0-beta1` tag; publish as a prerelease.

<a name="c-maintainability"></a>

## C++ maintainability


DT1 and DT3 are future work; DT2's current precondition is documented. RE1 covers
the minimum documentation of current
usage preconditions for `0.1.0-beta1`; these entries do not require API
changes or a broader redesign before that release.

<a name="dt1-platformh-dependencies-and-global-effects"></a>

### DT1: platform.h dependencies and global effects


**Status.** Future C++ maintenance work.

**Problem.** `platform.h` exposes Windows macros, warning suppression,
linker pragmas, and transitive includes. `tcp.h` has no explicit branch for
unsupported platforms.

**Close when selected.** Inventory and justify each consumer-visible effect,
check public headers independently, and verify any local change with installed
package consumers. Do not broaden platform support or reorganize includes
without evidence.

<a name="dt2-indexed-getter-contract"></a>

### DT2: Indexed getter contract


**Status.** Current precondition documented; a checked API remains a separate
optional design decision.

**Problem.** `request::get_header(size_t)` and
`get_query_parameter(size_t)` use unchecked indexing; callers currently
need valid indices.

**Current contract.** The [request reference](../reference/protocol/http/v11/request.md)
requires `i < get_headers_length()` or `i < get_query_parameters_length()`, as
appropriate. A checked API is a separate optional change. Out-of-range
unchecked access is not a supported operation to exercise in tests.

<a name="dt3-response-framing-and-capacity-contract"></a>

### DT3: Response framing and capacity contract


**Status.** Future contract decision, not a confirmed independent bug.

**Already covered.** Response tests exercise conflicting CL/TE rejection,
deferred framing, Date generation/removal and exact/exceeded head capacity.
Those cases are not missing implementation work.

**Problem.** Manual Content-Length or Transfer-Encoding can override
deferred response framing. Define caller preconditions or validation,
supported combinations, operation order, and failure behavior.

**Close when selected.** Define and test shorter/longer explicit lengths,
manual Transfer-Encoding and their ordering/ownership preconditions.
Verify failure recovery for any newly rejected combination. Preserve the
existing Date and capacity checks; keep head capacity distinct from body
storage and avoid an unrelated serializer redesign.

<a name="beyond-the-first-release"></a>

## Beyond the first release


F3-F5 and F7 are future features outside `0.1.0-beta1`.

<a name="f3-progressive-streaming-and-sse"></a>

### F3: Progressive streaming and SSE


**Status.** Deferred future feature. Current handlers finish producing
responses before handoff; transport draining is not progressive streaming.

**Scope to decide.** Represent response start, fragments, completion and
errors with byte-based backpressure.

**Close when selected.** Test cancellation, slow clients, partial errors,
and response order without regressing the one-shot path. Benchmarking needs
a separate explicit request.

<a name="f4-ordered-upgrade-barrier"></a>

### F4: Ordered upgrade barrier


**Status.** Deferred future feature; prerequisite for F5.

**Scope to decide.** Deliver the 101 response in order before transferring
the channel, stop HTTP decoding at that boundary, and pass residual bytes
to the new codec. Keep the contract independent of IOCP and epoll.

**Close when selected.** Test previous responses, already received bytes,
closure, and errors with a dummy codec.

<a name="f5-websockets"></a>

### F5: WebSockets


**Status.** Deferred future feature. Upgrade intent and
Sec-WebSocket-* headers are modeled, but no transport upgrade occurs.

**Scope to decide.** Handshake, framing, fragmentation, ping/pong/close,
externally initiated sends, and bidirectional backpressure depend on F4.

**Close when selected.** Define the protocol contract and test fragmented
messages, simultaneous closure, errors, and slow clients on both platforms.

<a name="f7-shutdown-with-draining"></a>

### F7: Shutdown with draining


**Status.** Deferred future feature; no bounded drain service is provided.

Current Linux stop cancels pending output after active synchronous calls
return. Windows retains its accepted-send and real-I/O drain behavior. Neither
transport executes application tasks or waits for independently suspended
handlers. TLS preserves those administrative semantics and does not promise a
negotiated TLS close_notify exchange during stop.

**Scope to decide.** A future deadline/cancellation policy must define when
acceptance stops and how already accepted I/O is handled, without changing the
current TCP contract implicitly or adding an application executor.

**Close when selected.** Qualify active sends, idle peers, repeated stop and
single cleanup on both backends. Until then, use the current TCP and TLS
lifecycle contracts; there is no separate quiescence or output-credit service.
