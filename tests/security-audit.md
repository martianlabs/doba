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

### <a href="../resources/docs/reference/entry-accent.svg#gh-light-mode-only"><img src="../resources/docs/reference/entry-accent.svg" alt="" width="4" height="20"></a><a href="../resources/docs/reference/entry-accent-dark.svg#gh-dark-mode-only"><img src="../resources/docs/reference/entry-accent-dark.svg" alt="" width="4" height="20"></a> The response checker was too forgiving

The old TLS helper accepted duplicate Content-Length, CL with Transfer-Encoding
and status 099. The C++ helper also missed invalid field/status cases.
Both now reject those inputs, with valid replies as positive controls.
This was a checker bug; it didn't show that doba sent those replies.

<a name="2-child-sanitizer-findings-could-be-discarded"></a>

### <a href="../resources/docs/reference/entry-accent.svg#gh-light-mode-only"><img src="../resources/docs/reference/entry-accent.svg" alt="" width="4" height="20"></a><a href="../resources/docs/reference/entry-accent-dark.svg#gh-dark-mode-only"><img src="../resources/docs/reference/entry-accent-dark.svg" alt="" width="4" height="20"></a> Good replies could hide bad shutdowns

Some wrappers threw away stderr when stopping a child server. They now inspect
it too. Tests feed them ASan/LSan/MSan/TSan/UBSan reports from children that exit
zero and require failure. Harmless sanitizer startup messages remain okay.

<a name="3-reader-coverage-needed-a-realistic-admission-window"></a>

### <a href="../resources/docs/reference/entry-accent.svg#gh-light-mode-only"><img src="../resources/docs/reference/entry-accent.svg" alt="" width="4" height="20"></a><a href="../resources/docs/reference/entry-accent-dark.svg#gh-dark-mode-only"><img src="../resources/docs/reference/entry-accent-dark.svg" alt="" width="4" height="20"></a> Readers needed a busier test

A one-slot fixture wasn't enough. The new socket case uses default HTTP limits,
three clients, ten requests each and one/four workers. It mixes sync/async
handlers, HEAD and binary readers up to 512 KiB, then checks every byte, reply
order, forbidden successors and released source owners.

<a name="4-a-shutdown-test-inferred-scheduling-from-sleeps"></a>

### <a href="../resources/docs/reference/entry-accent.svg#gh-light-mode-only"><img src="../resources/docs/reference/entry-accent.svg" alt="" width="4" height="20"></a><a href="../resources/docs/reference/entry-accent-dark.svg#gh-dark-mode-only"><img src="../resources/docs/reference/entry-accent-dark.svg" alt="" width="4" height="20"></a> Sleeping was not synchronization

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
