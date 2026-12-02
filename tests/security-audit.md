<a name="test-security-and-integrity-audit"></a>
<h1>
  <a href="../resources/tests/security-audit/h1-test-security-and-integrity-audit.svg#gh-light-mode-only">
    <img src="../resources/tests/security-audit/h1-test-security-and-integrity-audit.svg" alt="Checking the tests">
  </a>
  <a href="../resources/tests/security-audit/h1-test-security-and-integrity-audit-dark.svg#gh-dark-mode-only">
    <img src="../resources/tests/security-audit/h1-test-security-and-integrity-audit-dark.svg" alt="Checking the tests">
  </a>
</h1>

The [current audit](#current-audit) follows every suite through a staged review.

Tests can be wrong too. This is what the **2026-11-04** review found, what we
fixed and what still needs work. It covers TCP, TLS and cooperative HTTP on
Linux and Windows.

<a name="method-and-scope"></a>
<h2>
  <a href="../resources/tests/security-audit/h2-method-and-scope.svg#gh-light-mode-only">
    <img src="../resources/tests/security-audit/h2-method-and-scope.svg" alt="How we checked">
  </a>
  <a href="../resources/tests/security-audit/h2-method-and-scope-dark.svg#gh-dark-mode-only">
    <img src="../resources/tests/security-audit/h2-method-and-scope-dark.svg" alt="How we checked">
  </a>
</h2>

We looked for weak assertions, lost child-process errors, timing guesses and
ownership mistakes. The closer review focused on parsing, reply bytes,
lifetimes and native concurrency. It wasn't a line-by-line proof of every test.
The original inventory and logs are in `out/security-audit/2026-11-04`.

<a name="threat-and-coverage-matrix"></a>
<h2>
  <a href="../resources/tests/security-audit/h2-threat-and-coverage-matrix.svg#gh-light-mode-only">
    <img src="../resources/tests/security-audit/h2-threat-and-coverage-matrix.svg" alt="What we cover">
  </a>
  <a href="../resources/tests/security-audit/h2-threat-and-coverage-matrix-dark.svg#gh-dark-mode-only">
    <img src="../resources/tests/security-audit/h2-threat-and-coverage-matrix-dark.svg" alt="What we cover">
  </a>
</h2>

| Area | What gets checked | Still to push harder |
| --- | --- | --- |
| HTTP input | Conflicting framing, bad bytes, fragments, exact limits and rejection before successor dispatch. | Broader malformed grammars and comparisons with independent servers. |
| Reply bytes | Serialization, header injection and independent parsers reading real socket output. | Helpers cover their test cases, not every HTTP response form. |
| Ownership | Overwritten RX, requests outliving decoders, cancelled tasks and retained readers. | More allocation failures and schedules. |
| Native TCP | Partial sends, EAGAIN, early IOCP completions, stale wakes, stop/restart and resource cleanup. | More forced races. Windows ASan isn't a race detector. |
| TLS | Verified peers, tiny BIOs, KeyUpdate, corrupt records and incomplete handshakes beside healthy clients. | Stateful native/TLS fuzzing and connection exhaustion. |
| Resource limits | Admission, queued bytes, slow readers, disk spill and recovery. | Long-running load. Logical byte limits aren't RSS limits. |
| Files, cache and routes | Traversal, links, invalidation races, route choice and credential parsing. | Wider filesystem fault sequences; application authorization remains the app's job. |
| Runners | Failed assertions, timeouts, missing groups and child sanitizer reports. | Keep checking that failures fail for the intended reason. |

<a name="confirmed-weaknesses-and-corrections"></a>
<h2>
  <a href="../resources/tests/security-audit/h2-confirmed-weaknesses-and-corrections.svg#gh-light-mode-only">
    <img src="../resources/tests/security-audit/h2-confirmed-weaknesses-and-corrections.svg" alt="What needed fixing">
  </a>
  <a href="../resources/tests/security-audit/h2-confirmed-weaknesses-and-corrections-dark.svg#gh-dark-mode-only">
    <img src="../resources/tests/security-audit/h2-confirmed-weaknesses-and-corrections-dark.svg" alt="What needed fixing">
  </a>
</h2>

<a name="1-response-oracles-could-accept-malformed-output"></a>

###  The response checker was too forgiving

The old TLS helper accepted duplicate Content-Length, CL with Transfer-Encoding
and status 099. The C++ helper also missed invalid field/status cases.
Both now reject those inputs, with valid replies as positive controls.
This was a checker bug; it didn't show that doba sent those replies.

<a name="2-child-sanitizer-findings-could-be-discarded"></a>

###  Good replies could hide bad shutdowns

Some wrappers threw away stderr when stopping a child server. They now inspect
it too. Tests feed them ASan/LSan/MSan/TSan/UBSan reports from children that exit
zero and require failure. Harmless sanitizer startup messages remain okay.

<a name="3-reader-coverage-needed-a-realistic-admission-window"></a>

###  Readers needed a busier test

A one-slot fixture wasn't enough. The new socket case uses default HTTP limits,
three clients, ten requests each and one/four workers. It mixes sync/async
handlers, HEAD and binary readers up to 512 KiB, then checks every byte, reply
order, forbidden successors and released source owners.

<a name="4-a-shutdown-test-inferred-scheduling-from-sleeps"></a>

###  Sleeping was not synchronization

A Windows stop test guessed its phase with sleeps and never inspected its
8 MiB reply. It now holds the callback, observes listener refusal, checks that
stop is waiting, releases the callback and validates the whole payload.
Receiving bytes still isn't proof of an IOCP completion.

<a name="new-stateful-checks"></a>
<h2>
  <a href="../resources/tests/security-audit/h2-new-stateful-checks.svg#gh-light-mode-only">
    <img src="../resources/tests/security-audit/h2-new-stateful-checks.svg" alt="Following a whole conversation">
  </a>
  <a href="../resources/tests/security-audit/h2-new-stateful-checks-dark.svg#gh-dark-mode-only">
    <img src="../resources/tests/security-audit/h2-new-stateful-checks-dark.svg" alt="Following a whole conversation">
  </a>
</h2>

The [engine model](fuzz/engine_case.h) follows mixed handlers, fragmented and
overwritten input, delayed readers and rejection through to ordered output.
It checks progress and owner cleanup too. The fixed suite and fuzzer share
the model; [input bounds live here](fuzz/README.md).

TLS checks corrupt real authenticated records and require no delivered plaintext
or revived processing. Native clients also leave handshakes unfinished while
a healthy peer makes progress. That doesn't create a library handshake timeout.

<a name="qualification-and-interpretation"></a>
<h2>
  <a href="../resources/tests/security-audit/h2-qualification-and-interpretation.svg#gh-light-mode-only">
    <img src="../resources/tests/security-audit/h2-qualification-and-interpretation.svg" alt="Runs and results">
  </a>
  <a href="../resources/tests/security-audit/h2-qualification-and-interpretation-dark.svg#gh-dark-mode-only">
    <img src="../resources/tests/security-audit/h2-qualification-and-interpretation-dark.svg" alt="Runs and results">
  </a>
</h2>

Local results from the 2026-11-04 review, before the later qualification groups:

| Run | Result |
| --- | --- |
| Full Release suites | Linux GCC 20/20 groups; Windows MSVC 21/21. Inventories passed. |
| Affected sanitizer groups | Linux ASan/UBSan/TSan: 9/9 each; Windows ASan/UBSan: 10/10 each. |
| Repeats | Engine model: 200; binary integrity: 20; Windows 8 MiB stop case: 20. All passed in their selected sanitizer builds. |
| Engine fuzzing, ASan/UBSan | 193,254 Linux and 113,319 Windows inputs, 61 seconds each; replay passed too. |
| Runner controls | Missing groups and exit-zero sanitizer reports failed as intended. |

The [coverage snapshot](qualification/BASELINE.md) and
[policy runs](qualification/POLICIES.md#local-validation-2026-11-11) record the
later checks. Passing these runs means no findings in those runs, not that
we've run out of bugs to find.

<a name="prioritized-remaining-work"></a>
<h2>
  <a href="../resources/tests/security-audit/h2-prioritized-remaining-work.svg#gh-light-mode-only">
    <img src="../resources/tests/security-audit/h2-prioritized-remaining-work.svg" alt="Still on the list">
  </a>
  <a href="../resources/tests/security-audit/h2-prioritized-remaining-work-dark.svg#gh-dark-mode-only">
    <img src="../resources/tests/security-audit/h2-prioritized-remaining-work-dark.svg" alt="Still on the list">
  </a>
</h2>

- Fuzz native TCP/TLS lifecycles and filesystem/cache operations with sequences
  of actions, not just input bytes.
- Force allocation, spill, short-read/write and kernel failures at more points.
  Check cleanup and recovery each time.
- Remove selected synchronization steps in private copies and make controlled
  schedules catch double completion, late timers and stale contexts.
- Add more numeric/grammar extremes and make helper clock tests less sensitive
  to a busy runner. The 600/850 ms helper checks can still be upset by long stalls.
- Run sustained overload for longer and check recovery after the load drops.

The [release tools](qualification/README.md) already add measured coverage,
repeatable case order and longer nightly fuzz budgets. The next useful test
forces a missed failure path; another unchanged green run may not tell us much.

<a name="current-audit"></a>
<h2>
  <a href="../resources/tests/security-audit/h2-current-audit.svg#gh-light-mode-only">
    <img src="../resources/tests/security-audit/h2-current-audit.svg" alt="Current audit">
  </a>
  <a href="../resources/tests/security-audit/h2-current-audit-dark.svg#gh-dark-mode-only">
    <img src="../resources/tests/security-audit/h2-current-audit-dark.svg" alt="Current audit">
  </a>
</h2>

**2026-11-30 — Stage 0: inventory.** Before trusting another green run, we need
to know what actually gets checked. The
[snapshot](qualification/baselines/test-audit-2026-11-30.json) pins commit
`2937c65` and assigns 463 files to the review stages. That includes all 215 test
translation units: 214 belong to configured targets; one is compiled directly
by the middleware contract checks.

Native CMake and CTest listings give these registered groups:

| Platform | No examples, plain | Examples, plain | Examples, TLS and full driver |
| --- | --- | --- | --- |
| Linux | 21 | 22 | 29 |
| Windows | 23 | 24 | 31 |

Registration is not execution. The previous Linux validation was reused after
checking the source hashes. Windows was configured and listed, not executed.
Standalone package consumers, fuzzers, mutations and qualification tools have
their own entries. Intentional failure probes are marked separately.

Two CI details need follow-up: the workflow does not enable the full HttpArena
driver, and the dedicated TLS job does not explicitly select the middleware
check. Other execution paths must be considered before calling a case missing.

Stage 0 is an inventory, not a quality verdict. Its raw configuration and listing
evidence stays outside the repository, under `doba-test-audit-20261130-stage0`.

**Stage 1: runners and helpers.** The reproduced ASan shutdown error now fails
the TLS verifier. Child shutdown checks both output streams and the actual exit
reason; a timeout also checks cleanup. Negative controls cover diagnostics,
unexpected exits, repeated stops and deadlines. Independent mutations check that
removing a protection really makes a test complain.

The [progress record](qualification/test-audit-progress.json) keeps the results
and remaining findings. Linux passes all 29 CTest groups. Windows passes 29 of
31 groups plus a separate plain driver check; the full driver and TLS middleware
fixture remain blocked by strict compiler errors in gzip size conversion and
`NOMINMAX` redefinition. Those are recorded for the adapter/public-header review,
not hidden by weaker flags. Sanitized helper metatests run separately.

Stage 1 evidence stays under `doba-test-audit-20261130-stage1`, outside the repo.
Next: classify each test against the contract it claims to check.

**Stage 2: one record per case.** The
[case register](qualification/test-audit-cases.json) matches all 1,396 declarations
against native Linux and Windows listings. Repeated runs of the same case count
once. Standalone checks, six compile controls and 18 supporting probes are kept
separate.

Manual review starts with 65 test cases: 54 adequate for their scenario, five
weak, one incomplete and five compilation/API checks. Another 1,313 cases still
need review in their subsystem stages. A passing run or an assertion count does
not promote a pending case to adequate. Each decision records its scope, reason,
counterexample and evidence; source changes require reassessing affected reviews.

One more gap showed up: a partial-receive deadline test can pass a broken helper
if its producer sends after the timeout. The experiment uses isolated copies;
the current helper preserves its deadline. This fixture issue is recorded as
`A11` for the transport review.

The negative compile checker also accepts a compiler crash after the expected
diagnostic. A controlled proxy reproduces that false green while delegating the
valid case to real g++. The five rejection controls are marked incomplete under
`A12`; no crash of the installed compiler was observed.

Stage 2 evidence stays outside the repo, under
`doba-test-audit-20261130-stage2`.

The register and review rules are ready for the subsystem reviews.

**Stage 3: common utilities, storage and tasks.** All 120 cases in this scope
now have a manual assessment. We removed the function-address tautology, checked
reused UTC output, made cache hits happen before invalidation, and tightened
nested-task exception checks. Storage now has direct spill, unlink and rebind
controls, including missing shared ownership. Independent file readers compare
complete binary streams.

Isolated programs check native file-handle ownership and signal cleanup. Linux
uses real signals; Windows checks the console-registration API through a
replacement, without sending events to a shared console.

The four affected CTest groups pass on Linux and Windows with strict warnings.
Common unit cases also pass Clang ASan/UBSan. Thirteen selected compiled mutants
fail their checks. Four of those defects passed the original tests: always-missing
cache lookups, a wrong nested exception, and two destination-handle leaks.

At this stage, the register reconciled 1,404 declarations, with 177 assessed cases,
18 supporting probes and 1,209 cases still pending. The weak `hash_map` header
isolation check stays open for stage 9. Native fault-injection and concurrency
limits are explicit in the progress record; passing these scenarios does not
prove every failure path or schedule.

Stage 3 evidence stays under `doba-test-audit-20261130-stage3`, outside the repo.
Next: HTTP parsing, headers, framing, bodies and serialization.

**Stage 4 is in progress.** The first block reviews 98 current cases, including
all 70 body-reader, body-writer and framing cases. Header grammars and other
message tests keep their own pending records; a passing suite does not review
them for us.

Five compiled faults passed the original selected tests: consuming bytes before
their fragment arrived, consuming a successor byte for a zero-length body,
corrupting an interior spilled byte, copying supposedly borrowed serialization
storage, and aliasing nonadjacent target enum values. The revised tests reject
all five. Native read-error controls, bounded output counts, partial borrowed
views and automatic fixture cleanup fill more gaps. One weaker duplicate chunk
size case was removed in favor of its stronger counterpart.

The whole unit suite passes on Linux and Windows with strict warnings. A Linux
Clang ASan/UBSan subset executes 355 cases successfully; only 98 have received
this block's manual assessment. At that point the register reconciled 1,405
declarations, with 274 assessed cases globally and 747 pending in stage 4.

Evidence stays outside the repo under `doba-test-audit-20261201-stage4`.

**Decoder block.** All 205 decoder cases now have a manual assessment, including
one already covered by the first block. The fixture checks that successful
results contain a request and that remaining bytes point at the actual input
suffix. Its callback also has an exactly-once control. Body reads compare full
binary contents, and cleanup tests first observe the file they expect to remove.

Three original cases passed compiled faults that omitted the request, returned
the wrong remainder pointer or corrupted an interior byte after unlink. Their
revised checks fail. The whole unit suite passes on Linux and Windows with
strict warnings; all 205 decoder cases also pass Linux Clang ASan/UBSan.

One claim remains incomplete: the large-limits case checks functional success,
not allocation volume. A constructor calling `reserve(1 MiB)` still passes. The
allocation/qualification review owns that gap as `A24`.

Stage 4 now has 302 distinct assessed cases and 544 still pending. The global
register reconciles 1,406 declarations, with 478 assessed test cases. The stage
stays open for the remaining header, message and HTTP integration blocks.
Decoder evidence stays under `doba-test-audit-20261201-stage4-decoder`, outside
the repo.

**Headers, rules and helper block.** We reviewed 121 cases across the HTTP/1.1
header handlers, their context rules and the common HTTP helpers. Four
Content-Length cases already had an assessment; this adds 117 new reviews.
Checks now compare complete selected lists and decimal values, verify borrowed
buffer pointers, and cover accumulated limits and documented partial state on
rejection. The remaining common-field grammar files keep their pending status.

Seven compiled faults passed the original selected tests: lost Forwarded values,
repeated Connection options, wrong decimal results, copied trimming storage,
early acceptance after upgrade, unsigned count underflow and lost partial
Expect state. The revised tests reject all seven. These experiments expose gaps
in the old tests, not defects found in the production implementation.

The whole unit suite passes on Linux and Windows with strict warnings. All 121
cases in this block also pass Linux Clang ASan/UBSan. Temporary builds, controlled
copies and logs stay outside the repo under
`doba-test-audit-20261201-stage4-headers`.

Stage 4 now has 419 distinct assessed cases and 427 pending. Globally, 595 test
cases have an assessment and 793 remain pending, alongside 18 supporting probes.
The register still reconciles 1,406 declarations. Stage 4 stays open for the
remaining common-field grammars, message cases and HTTP integration behavior;
the allocation-observation gap `A24` remains assigned to stage 10.

**Negotiation, ranges and CORS grammar block.** Another 60 cases now have a
manual assessment, across twelve common-header files. Invalid list members are
checked before, between and after valid members. These are syntax checkers;
their tests do not certify codec selection or a CORS authorization policy.

Seven compiled controls exposed false greens in the original translation units:
three negotiation checkers could validate just the first member, while ranges
and three CORS list wrappers could miss an invalid interior member. The revised
tests reject all seven. Three more controls were already detected by the old
tests: empty ranges, case-insensitive credentials and the same interior-skipping
fault through Request-Headers. Those count as existing checks, not new fixes.

The whole unit suite passes on Linux and Windows with strict warnings. All 60
scoped cases pass Linux Clang ASan/UBSan. Temporary builds and copied faults stay
outside the repo under `doba-test-audit-20261201-stage4-negotiation`.

Stage 4 has 479 distinct assessed cases and 367 pending. Globally, 655 test cases
have an assessment and 733 remain pending. The 1,406 declarations still reconcile
with the native runner listings. The stage stays open for the remaining common
field grammars, message tests and HTTP integration behavior.

Reconciliation also detected external commit `a14e9ed`, which adds JSON/gzip
verification to the HttpArena adapter tests. Its earlier standalone assessment
is archived and pending reassessment in stage 9; the old missing-JSON conclusion
does not describe the new source. This block does not validate those changes.

**Authentication, cache directives and Vary block.** We reviewed another 32 cases
in six files. Five quoted-value paths now compare all 256 unescaped bytes against
an explicit alphabet. Parameter/directive lists check malformed members in each
selected position, with valid three-member lists as positive controls.
Challenge tests also check that a bare scheme ends the previous parameter list
and that a later challenge can open its own list.

Nine compiled controls passed the original selected translation units and fail
with the strengthened tests: four incorrect ASCII-only wrapper guards, one stale
challenge state and four skipped interior members. Cache-Control already caught
the ASCII-only control. These observations concern the selected files; they do
not establish that the whole original repository suite would pass each fault.
The experiments use copied code and do not report production-library defects.

The whole unit suite passes on Linux and Windows with strict warnings. All 32
scoped cases pass Linux Clang ASan/UBSan. Temporary builds, copied faults and logs
stay outside the repo under `doba-test-audit-20261201-stage4-auth-cache`.

Stage 4 now has 511 distinct assessed cases and 335 pending. Globally, 687 test
cases have an assessment and 701 remain pending. The 1,406 declarations still
reconcile with native listings. Syntax checks here do not verify credentials,
perform a challenge exchange, enforce caching policy or define cache keys.

**Dates and conditional fields block.** Another 50 cases now have a manual
assessment, across ten files. Date-name tests keep all weekday/month combinations
and reject selected lowercase initials. Date wrappers check their documented
digit-only numeric fields, and all three layouts reject selected appended bytes.
Tag-list tests place malformed members before, between and after valid tags,
with a valid three-member list as calibration. If-Range now checks all 256 payload
bytes in both strong and weak tag forms.

Four compiled controls passed the original selected translation units and fail
with the strengthened tests: case-insensitive month matching, two tag parsers
skipping interior members, and an ASCII-only If-Range guard. ETag already rejected
the ASCII-only control; Retry-After already rejected conversion through size_t.
These are scoped observations of selected test files, not proof that the whole
original repository suite would pass each fault or reports of production bugs.

The whole unit suite passes on Linux and Windows with strict warnings. All 50
scoped cases pass Linux Clang ASan/UBSan. Temporary builds, copied faults and logs
stay outside the repo under `doba-test-audit-20261201-stage4-dates`.

Stage 4 has 561 distinct assessed cases and 285 pending. Globally, 737 test cases
have an assessment and 651 remain pending; all 1,406 declarations still reconcile
with native listings. The stage stays open. These field checkers validate syntax,
not calendar validity, resource preconditions, cache freshness or retry timing.

**Content metadata block.** We reviewed another 24 cases in five files:
Content-Encoding, Content-Language, Content-Location, Content-Range and
Content-Type. Coding/language lists now reject malformed members in each selected
position, with valid three-member lists as calibration. Empty slots remain
allowed. Media-type parameters get the same position checks and an explicit
256-byte alphabet check inside quoted values.

Three compiled controls passed the original selected translation units and fail
with the strengthened tests: two skipped interior members and an unsatisfied
range length converted through size_t. Large decimal values now cover all three
range forms, with trailing junk rejected. Fragment acceptance and a required
parameter after an empty semicolon slot were already detected by the old tests.
These observations concern selected files, not a passing full original suite
under each fault or defects reported in production code.

The whole unit suite passes on Linux and Windows with strict warnings. All 24
scoped cases pass Linux Clang ASan/UBSan. Temporary builds, copied faults and logs
stay outside the repo under `doba-test-audit-20261201-stage4-content`.

Stage 4 has 585 distinct assessed cases and 261 pending. Globally, 761 test cases
have an assessment and 627 remain pending. All 1,406 declarations still reconcile
with native listings. The stage stays open; these checks do not decode bodies,
look up registered codecs/languages, resolve URIs or enforce numeric range
semantics.

**Cookies and injection samples block.** Another 13 cases now have a manual
assessment, across three files. Malformed cookie pairs and control-bearing
attributes reject in first, interior and final positions, with valid lists as
calibration. Set-Cookie compares all 256 payload bytes separately for quoted and
unquoted cookie values and for its opaque attribute text.

The field-level injection matrix grows from 31 to all 52 public common-header
checkers. Each selected reference sample must first accept; a bounded view must
ignore an invalid suffix. Every position then rejects C0 bytes except HTAB,
which some field grammars permit, and also DEL. Three CRLF/folding suffixes are
checked separately. This reviews two matrix cases, not the pending grammar cases
of every checker, and it does not certify end-to-end response splitting behavior.

Three compiled controls passed the original selected translation units and fail
with the strengthened tests: skipped interior Cookie pairs, skipped interior
Set-Cookie attributes and an invalid control admitted inside a quoted value.
Cookie already caught the backslash control. These are scoped observations of
selected files, not passing full original-suite runs or production bug reports.

The whole unit suite passes on Linux and Windows with strict warnings. All 13
scoped cases pass Linux Clang ASan/UBSan. Temporary builds, copied faults and logs
stay outside the repo under `doba-test-audit-20261201-stage4-cookies`.

Stage 4 has 598 distinct assessed cases and 248 pending. Globally, 774 test cases
have an assessment and 614 remain pending. All 1,406 declarations still reconcile
with native listings. The stage stays open; cookie storage and attribute semantics
are outside these syntax checks.

**Connection and method fields block.** Another 14 cases now have a manual
assessment, across Allow, Keep-Alive and Proxy-Connection. Malformed list members
reject in first, interior and final positions, with valid three-member lists as
calibration. Whitespace-only interior slots retain their allowed empty-element
behavior. Keep-Alive also compares all 256 unescaped quoted payload bytes against
an independent explicit alphabet.

Four compiled controls passed the original selected translation units and fail
with the strengthened tests: three skipped interior members and an ASCII-only
Keep-Alive guard. Allow already detected bypassed token validation. The new
evidence extends `A33` and `A34`; these are selected-file observations, not claims
that the full original suite passed each fault or production bug reports.

The whole unit suite passes on Linux and Windows with strict warnings. All 14
scoped cases pass Linux Clang ASan/UBSan. Two initial launches timed out in
automatic permission review; each retry succeeded. No test result was inferred
from a launch that did not run. Temporary builds, copied faults and logs stay
outside the repo under `doba-test-audit-20261201-stage4-connection`.

Stage 4 has 612 distinct assessed cases and 234 pending. Globally, 788 test cases
have an assessment and 600 remain pending. All 1,406 declarations still reconcile
with native listings. The stage stays open; these field syntax checks do not
compare registered routes, change connection lifetime or configure timeouts.

**URI, origin and mailbox block.** Another 20 cases now have a manual assessment,
across Location, Referer, Origin and From. Both percent-escape hex slots are
checked against all 256 candidate bytes in paths and queries, plus Location
fragments. From gets an independent 256-byte check for its supported quoted
local-part path. Malformed origins reject in each selected list position; empty
hosts/ports and large decimal ports retain the documented syntax-only contract.

Four compiled controls passed the original selected translation units and fail
with the strengthened tests: skipped interior origins, two missing second-hex
checks and an ASCII-only From guard. The original tests already caught disabled
Location fragments and ignored empty Origin elements. These are selected-file
observations, not passing full original-suite runs or production bug reports.
The new evidence records `A43`/`A44` and extends `A34`.

The whole unit suite passes on Linux and Windows with strict warnings. All 20
scoped cases pass Linux Clang ASan/UBSan. Temporary builds, copied faults and logs
stay outside the repo under `doba-test-audit-20261201-stage4-uri`.

Stage 4 has 632 distinct assessed cases and 214 pending. Globally, 808 test cases
have an assessment and 580 remain pending. All 1,406 declarations still reconcile
with native listings. The stage stays open; these checks do not resolve URIs,
establish origin trust, look up domains or verify mailbox delivery.

**Range and product fields block.** Another 15 cases now have a manual assessment,
across Range, Server and User-Agent. Closed, open and suffix byte ranges accept
the size_t maximum, overflowing decimals and 4096-digit values as syntax, while
appended junk rejects. Malformed range members reject in each selected position.
Product tests keep valid three-product lists and reject malformed later products
and trailing whitespace. Raw and escaped comment bytes get separate explicit
256-byte alphabet checks.

Three compiled controls passed the original selected translation units and fail
with the strengthened tests: skipped interior ranges, a suffix converted through
size_t and an ASCII-only Server guard. The original tests already caught arbitrary
extension text admitted for bytes and the ASCII-only User-Agent guard. These are
selected-file observations, not passing full original-suite runs or production
bug reports. The evidence records `A45`, `A46` and `A47`.

The whole doba_unit_tests group passes on Linux and Windows with strict warnings.
All 15 scoped cases pass Linux Clang ASan/UBSan. Temporary builds, copied faults
and logs stay outside the repo under `doba-test-audit-20261201-stage4-range-products`.

Stage 4 has 647 distinct assessed cases and 199 pending. Globally, 823 test cases
have an assessment and 565 remain pending. All 1,406 declarations still reconcile
with native listings. The stage stays open; these checks do not compare ranges
with a file size, identify capabilities or configure a running server.

**Sec-WebSocket field block: reviewed with open discrepancies.** We assessed all
25 cases in five files: 22 are adequate for their selected scenarios and three
legacy positive cases are weak. All 53 common-header test files now have manual
assessments, including those explicit weak results; this is not blanket
conformance approval.

Base64 checks now compare all 256 candidate bytes at each position in one/two
groups. Version tests cover 0..255, reject 256..999 and leading-zero variants,
and exercise malformed list members in each position. Valid three-member lists
calibrate protocol and extension checks. Three copied-code controls passed the
original selected files and fail now; two were already detected. This closes
the Base64 observation gap `A50` and extends `A33`.

Two actual discrepancies remain open against
[RFC 6455 sections 4.3 and 9.1](https://www.rfc-editor.org/rfc/rfc6455.html#section-4.3):

- `A48`: extension values are accepted even when their unescaped contents are
  not tokens, and empty parameter slots are tolerated. Two legacy positive
  cases endorse this behavior.
- `A49`: empty version lists are accepted and endorsed by a legacy positive
  case, instead of requiring a nonempty server version list.

An independent probe using the real, unmodified library headers exits **1**:
eight extension mismatches and three empty-version mismatches. Its four valid
controls accept. This is separate from the copied-code experiments. The probe
and snapshots stay outside the repo under
`doba-test-audit-20261201-stage4-websocket-headers`.

The ordinary doba_unit_tests group passes on Linux and Windows with strict
warnings; all 25 ordinary cases pass ASan/UBSan. Those green runs do not close
`A48` or `A49`. The legacy expectations are annotated and classified as weak,
pending coordinated validator, documentation and oracle corrections. This block
does not change production code or certify a complete WebSocket handshake.

Stage 4 has 672 distinct assessed cases and 174 pending manual assessments,
alongside the open corrections above. Globally, 848 test cases are assessed and
540 remain pending. All 1,406 declarations reconcile with native listings.

**Sec-WebSocket corrections: A48 and A49 closed.** Extension parameters now
require a name after each semicolon. Quoted values must unescape to a nonempty
HTTP token, and version lists must contain at least one version. The generic
HTTP parameter helpers retain their existing contract. Both reference pages
now describe the corrected field rules.

The official tests reject all eleven observed RFC-invalid inputs, including
through the HTTP/1.1 decoder. An independent token alphabet checks every byte
both literally and escaped inside quoted extension values. Valid escaped tokens,
bare parameters and comma lists with a nonempty member remain positive controls.
The shared injection matrix uses a valid quoted-token extension sample.

The same corrected ten-case extension/version binary fails against the old real
headers and passes against the fixed headers. The unchanged RFC probe goes from
eleven mismatches to zero; its four valid controls accept in both runs. These are
actual old/new-header comparisons, separate from the earlier injected faults.
Evidence and source snapshots stay outside the repo under
`doba-test-audit-20261201-stage4-websocket-fixes`; the previous failed evidence is
retained.

The full doba_unit_tests group passes on Linux and Windows with strict warnings.
All 232 scoped cases pass Clang ASan/UBSan: 25 WebSocket field cases, two injection
matrix cases and 205 decoder cases. Documentation build/check and all ten site
tests pass. The initial restricted documentation test could not fetch its local
Git fixture; a rerun with local-repository access passes.

Fourteen existing cases were reassessed, resolving the three weak positive
oracles. Globally, 848 cases are assessed: 825 adequate, four weak, two incomplete
and 17 compile/API cases; 540 remain pending. Stage 4 still has 672 distinct
assessed cases and 174 pending. All 1,406 declarations reconcile with native
listings. This closes the selected field grammar discrepancies, without claiming
a complete WebSocket handshake audit. Request/response cases and public constants
are next, followed by HTTP integration, limits/security and static-file behavior.

**Request/response and public constants: assessed.** This block adds 75 manual
assessments and revalidates the previously assessed borrowed-output case. Across
these 76 cases, 68 are adequate for their selected scenarios, seven cover
compile/API contracts and one remains incomplete.

Three copied-header faults expose gaps in the original named cases and are now
rejected by their revised counterparts:

- `A51`: the unread-body case checked reader presence without observing a usable
  reader or retained payload. It now reads the exact chunked payload after
  ownership transfer and destruction of the decoder/input. Request tests also
  guard optional values, readers and an unchecked header index before use, and
  overwrite all selected caller fields in the factory-lifetime check.
- `A52`: the bodyless move case cleared the body before observing the result.
  It now serializes the moved state directly and checks status, empty payload,
  zero length and absence of an offloaded source.
- `A53`: the regenerated Date was checked only for length. Independent checks
  now observe delimiters, digits, calendar validity, weekday and time ranges.

Each original selected case exits 0 under its compiled fault; the revised case
exits 1 with an assertion failure. These are isolated named-case controls, not
claims that the entire original suite accepted each fault. No production bug is
inferred from them. The response reader helper also rejects incomplete/failed
sources instead of comparing accumulated bytes alone.

The constant inventories independently match all current declarations: 39 header
names, eight method names, 47 status codes, 47 reason phrases and 47 status lines
with their 47 lengths. Five injected constant errors are already rejected by the
unchanged tests. Literal expectations remain separate from production values;
this does not certify every possible registered HTTP status or method.

The raw-reader test claiming a single copy checks bytes, source exhaustion and
output pointer identity, but cannot observe an extra intermediate copy. That
case remains **incomplete**, with instrumentation assigned to stage 10 under
the existing open `A24`. We retain the claim and the gap explicitly.

The full doba_unit_tests group passes on Linux GCC and Windows MSVC with strict
warnings. All 76 scoped cases pass Clang ASan/UBSan. Temporary builds, faults,
before/after sources and logs stay outside the repo under
`doba-test-audit-20261202-stage4-messages`. Production code is unchanged in this
block, and the previous evidence remains available.

Stage 4 now has 747 distinct assessed cases and 99 pending. Globally, 923 cases
are assessed and 465 remain pending: 892 adequate, four weak, three incomplete
and 24 compile/API assessments. All 1,406 declarations reconcile with both
native inventories. The next block covers the remaining HTTP unit wrappers,
policies/contracts and regression probes before integration, limits/security
and static-file behavior. Stage 4 and the global audit remain open.

**HTTP state/result/policy/enum and regression contracts: assessed.** All 13
cases in seven files now have manual assessments: nine are adequate for their
selected behavior and four cover compile/API values. Policy aggregate tests do
not establish runtime limit enforcement; enum tests do not establish every
rejection-to-status mapping.

Five copied-header comparisons identify four now-closed observation gaps:

- `A54`: connection tests compared only token text. They now check every selected
  view's address and observe safe in-place edits after guarding vector sizes.
- `A55`: the copy/move result case did not exercise move assignment with a
  nonempty request. It now checks both payloads and status after that operation.
  The unique-pointer case also checks optional/pointee presence and identity.
- `A56`: the queued-response case accepted incorrect lengths when its two body
  substrings remained ordered. It now compares both full wire responses against
  independent literals. The terminal-rejection case first proves valid dispatch
  on a fresh connection, then observes one error send, one close and no subsequent
  dispatch or output on either input or a processing turn.
- `A57`: context defaults omitted authority schemes and some target-authority
  members. Those empty/unknown values are now observed explicitly.

Each original isolated named case passes its compiled fault with exit 0; each
revised case fails an assertion with exit 1. This is not a claim that the full
original suite accepted those faults, nor a report of production defects. The
body-limit positive control also verifies an actual request, input exhaustion
and the complete payload at the exact configured boundary.

The unchanged policy and enum test files already reject three separate value
faults. Independent inventories match every current policy field/default
constant and every rejection/verdict enum name. No production code changes are
made in this block.

The full doba_unit_tests group passes on Linux GCC and Windows MSVC with strict
warnings. All 13 scoped cases pass Clang ASan/UBSan. Temporary builds, copied
headers, original test sources and logs stay outside the repo under
`doba-test-audit-20261202-stage4-contracts`; previous evidence is retained.

Stage 4 now has 760 distinct assessed cases and 86 pending. Globally, 936 cases
are assessed and 452 remain pending: 901 adequate, four weak, three incomplete
and 28 compile/API assessments. All 1,406 declarations reconcile with both native
inventories. HTTP server-facade unit cases, static-file behavior and HTTP
integration/limits/security remain next; the existing `A24` observation work
stays open for stage 10. Stage 4 and the global audit remain open.

**HTTP facade and unit static-file behavior: assessed.** This block adds 35
manual assessments in two files: 33 adequate for their selected scenarios, one
compile/API case and one incomplete resource-release claim. The transport is a
mock; these unit cases do not certify native accept loops or callback delivery.

Five copied-header faults now fail revised named cases that the original cases
accepted:

- `A58`: all three date parsers could return empty optionals and compare equal.
  Every valid format now requires the independent timestamp 784111777. Invalid
  dates reject, and literal SHA-256 vectors add 55/56/63/65-byte padding boundaries.
- `A59`: range payload/status checks omitted Content-Range. Cached and direct
  responses now require independent literal metadata and matching lengths, with
  full payload and clean source completion.
- `A60`: HEAD checks omitted inline bytes. Both inline body and source must now
  be empty, including HEAD with Range. The facade's error case also calibrates
  suppression with a fresh GET that must emit its error representation.
- `A61`: the retained cache-hit comparison could equate two null pointers.
  The hit must now be nonnull before checking that a missing request preserves it.
- `A62`: the lifecycle case did not observe transport callback registration.
  The mock now records whether both supplied callbacks are installed. This
  observes registration, not native callback invocation.

These five original isolated named cases exit 0 under their compiled faults;
the revised cases exit 1 with assertions. No passing full original-suite run or
actual production defect is inferred. Body helpers now include inline bytes and
reject failed/incomplete sources. Identity encoding explicitly lacks a coding
header, and the future-date clamp uses a standard-library UTC oracle rather than
the production static-file date parser.

`A64` closes a separate fixture-control gap: startup notification/release waits
are bounded and a scope guard releases the suspended start, waits for its future
and clears the captured callback. With transport startup skipped in a copied
header, the original named case exceeds an external five-second deadline; the
revised case exits 1 on its notification assertion after about three seconds.
This timeout comparison is distinct from a passing original case and does not
claim recovery from every possible production deadlock.

**A63 remains open.** The failed-start case observes registration reopening,
retry and a Date header, but does not observe release of the date-server owner
or thread. Removing that release from a copied failure hook leaves both the
original and revised named case green (exit 0). The case is explicitly incomplete.
Stage 10 must instrument ownership/resource behavior in isolation, including
repeated failures and a concurrent legitimate owner. Native/sanitizer success
does not close this finding or the earlier `A24` observation work.

The full doba_unit_tests group passes on Linux GCC and Windows MSVC with strict
warnings. All 35 scoped cases pass Clang ASan/UBSan. Temporary builds, copied
faults, original sources, oracle provenance and logs stay outside the repo under
`doba-test-audit-20261202-stage4-static-facade`. Production code is unchanged in
this block; previous evidence remains available.

Stage 4 now has 795 distinct assessed cases and 51 pending integration cases.
Globally, 971 cases are assessed and 417 remain pending: 934 adequate, four weak,
four incomplete and 29 compile/API assessments. All 1,406 declarations reconcile
with both native inventories. All current stage-4 HTTP unit cases have an
assessment, including explicit incomplete results. HTTP integration remains next;
stage 4 and the global audit stay open.

**TCP integration limits and security: assessed.** Eight cases in two files now
have adequate assessments for their selected scenarios. These include request
head/query/chunk limits, one-byte receive blocks, hostile input, valid target
forms, separate Host/target authorities and incomplete-client isolation.

- `A65` closes a query-retention oracle gap: the original case observed only
  the parameter count. Selected 127/128-entry queries now use distinct values
  and compare every returned name/value, including ignored empty pairs. The
  129-entry input still rejects without dispatch.
- `A66` closes a negative-only security calibration gap: valid GET/POST sentinel
  routes are installed, a fresh valid GET succeeds before the hostile corpus,
  and another succeeds after each rejection. Atomic dispatch counts distinguish
  each rejected connection from subsequent healthy ones.

Compiled isolated TCP controls show the original cases exit 0 with corrupted
query values or disabled normal routing; the revised cases exit 1 with assertions.
A separate reduced-capacity control is already rejected by the original query
case and remains rejected now. These are copied-header faults, not production
defects or claims that the full original suite passed those faults.

Head-limit acceptance now observes the actual handler payload and no dispatch
during the selected incomplete fragment. Chunk-extension/trailer limits also
check handler counts at both sides of their boundaries. The slow-client case
sets exactly one worker on both platforms, observes no initial output, serves
a healthy client and then completes both previously incomplete requests with
exact statuses and bytes. This establishes the observed finite schedule rather
than exhaustive starvation resistance.

The whole doba_integration_tests group passes on Linux GCC and Windows MSVC
with strict warnings. All eight scoped TCP cases pass Clang ASan/UBSan. Temporary
builds, copied faults, original sources and logs stay outside the repo under
`doba-test-audit-20261202-stage4-integration-limits-security`. Shared receive
helpers and production code are unchanged in this block; previous evidence is
retained.

Stage 4 now has 803 distinct assessed cases and 43 pending: 28 server/framing,
eight outgoing-response and seven static-file integration cases. Globally, 979
cases are assessed and 409 remain pending: 942 adequate, four weak, four
incomplete and 29 compile/API assessments. All 1,406 declarations reconcile with
both native inventories. `A24` and `A63` stay open. Outgoing-response integration
is next; stage 4 and the global audit remain open.

**Outgoing TCP responses: assessed.** Eight cases in one file now have adequate
assessments for their selected chunk, binary, clear/bodyless-status, error, HEAD,
incomplete-file and terminal-drain scenarios.

Three copied-header faults expose now-closed gaps:

- `A67`: the truncated-file case could pass if every file request was dropped
  immediately. The same file must first deliver all six bytes successfully. The
  second invocation truncates it; closure may leave only a prefix of an
  independently fixed header and one-byte payload. Empty failed output remains
  permitted, but cannot substitute for the required healthy read or second
  handler invocation. The receive loop now has an absolute deadline.
- `A68`: the terminal-drain case declared a later route without sending its
  request. It now coalesces that request after the closing response, checks no
  trailing bytes and requires no later dispatch. Four body forms are exercised:
  inline, explicit common reader, offloaded string and chunked writer. The former
  reader-labelled string path is retained separately rather than mistaken for
  an explicitly adopted reader.
- `A69`: a recovery reply with body ok but an incorrect status passed the old
  body-only assertion. Each failure now has its own fresh-client recovery with
  exact 200 status and payload. Successor and prior-calibration replies also
  check status alongside bytes.

Each original isolated named case exits 0 with its compiled fault; the revised
case exits 1 with an assertion. A separate length-plus-one control is rejected
by both versions of the binary-response case. These are selected copied-header
experiments, not production bugs or full original-suite survival claims.

The whole doba_integration_tests group passes on Linux GCC and Windows MSVC
with strict warnings. All eight scoped TCP cases pass Clang ASan/UBSan. Temporary
builds, copied faults, original sources and logs stay outside the repo under
`doba-test-audit-20261202-stage4-integration-responses`. Production and shared
receive helpers are unchanged; prior evidence remains available.

Stage 4 now has 811 distinct assessed cases and 35 pending: 28 server/framing
and seven static-file integration cases. Globally, 987 cases are assessed and
401 remain pending: 950 adequate, four weak, four incomplete and 29 compile/API
assessments. All 1,406 declarations reconcile with both native inventories.
`A24` and `A63` stay open. Server/framing integration is next; stage 4 and the
global audit remain open.

**Server/framing TCP integration: assessed.** All 28 cases in the server file
now have adequate assessments for their selected wildcard, persistence,
fragmentation, body, HEAD, rejection, half-close and interim-response scenarios.
Their timed observations cover finite schedules, not every possible packet or
worker interleaving.

Five now-closed findings are demonstrated by seven isolated named-case controls:

- `A70`: the long-response case submitted its successor only after receiving
  the entire large body. Both requests are now sent together; the independent
  parser must receive the complete 131089-byte reply and its short successor.
- `A71`: incomplete raw/chunked EOF cases could pass if all echo requests were
  dropped. Each now first proves a complete valid echo through the same route
  and framing, then requires no additional dispatch for the incomplete request.
- `A72`: the coalesced/partial-successor case checked only bodies. All three
  replies now require exact 200 statuses as well.
- `A73`: the two invalid-header cases could pass with normal routing disabled.
  Each watched route now serves a valid request first; the rejected pipeline
  must leave its observed dispatch count unchanged.
- `A74`: streamed HEAD used an ad hoc header reader that accepted duplicate
  Date fields. It now uses the qualified independent response parser, checks
  selected framing metadata and requires a full 200 successor.

The seven original isolated named cases exit 0 under five forced copied-header
faults; the revised cases exit 1 with assertions. These comparisons do not claim
that the full original suite accepted those faults, or that production contains
the injected defects. Other assessments retain precise scope: selected payload
lengths around a nominal memory threshold do not instrument physical spilling,
and acceptance of malformed conditional dates does not implement application
validator evaluation.

The whole doba_integration_tests group passes on Linux GCC and Windows MSVC
with strict warnings. All 28 scoped TCP cases pass Clang ASan/UBSan. Temporary
builds, copied faults, original sources and logs stay outside the repo under
`doba-test-audit-20261202-stage4-integration-server`. Production and shared
receive helpers are unchanged; prior evidence remains available.

Stage 4 now has 839 distinct assessed cases and seven static-file integration
cases pending. Globally, 1015 cases are assessed and 373 remain pending: 978
adequate, four weak, four incomplete and 29 compile/API assessments. All 1,406
declarations reconcile with both native inventories. `A24` and `A63` stay open.
Static-file integration is next; stage 4 and the global audit remain open.
