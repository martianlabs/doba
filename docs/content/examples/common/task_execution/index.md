<a name="controlled-task-ownership"></a>

# Drive a coroutine to completion

Let's run a task that yields, waits briefly and finishes. You'll supply its turns from the calling thread and check that all three steps ran.

<!-- tutorial-run -->

## Walk through the example

The executable prints `Completed steps: 3` after a yield and a short sleep.

`task_execution` owns a lazy task through suspension and completion. This
standalone example supplies turns from the calling thread; `sleep_until`
belongs to the example, not the task utility or transport. No executor is
created or injected. The HTTP engine translates readiness/deadlines into
generic native processing turns; TCP and TLS support that path on both OSes.

`cancel()` can instead destroy a suspended task without running the remaining
body. All calls must be serialized with the coroutine. Only `yield()` and
`sleep_for()` are supported.

See [the API contract](../../../reference/common/task_execution.md).

## Make it yours

Change the sleep duration in the source, rebuild and run. It should still print **Completed steps: 3**. The calling loop decides when to give the task another turn.
