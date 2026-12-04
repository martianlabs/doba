<a name="test-helpers"></a>
<h1>
  <a href="../../resources/tests/helpers/h1-test-helpers.svg#gh-light-mode-only">
    <img src="../../resources/tests/helpers/h1-test-helpers.svg" alt="Test helpers">
  </a>
  <a href="../../resources/tests/helpers/h1-test-helpers-dark.svg#gh-dark-mode-only">
    <img src="../../resources/tests/helpers/h1-test-helpers-dark.svg" alt="Test helpers">
  </a>
</h1>

The tests can be awkward. Their housekeeping shouldn't be.

- [concurrency.h](concurrency.h): hold work at a known point, then release it
  safely during cleanup.
- [test_watchdog.h](test_watchdog.h): stop a stuck test and tell us which one.
- [platform.h](platform.h): pick the native helper so shared tests stay readable.
- [tool_process.h](tool_process.h): start child programs and check their shutdown.
- [tool_support.h](tool_support.h): shared checks, including sanitizer diagnostics.
- [tool_response.h](tool_response.h): read Content-Length replies independently
  of doba's parser.

Use `process::stop()` when the test asks a server child to finish. It checks the
exit reason and both output streams, including sanitizer errors. If the child
ignores the deadline, it is killed and reaped before the failure is reported.
Repeated stops are safe. For a normal `wait()`, the caller must check its result.
The destructor is a cleanup fallback, not a successful shutdown check.

Process-wide checks need their own executable. The common resource probe counts
native file handles around warmed-up ownership cycles. Signal checks also run
separately: real signals on Linux, a console-registration API replacement on
Windows. Neither changes handlers in the shared test runner.
