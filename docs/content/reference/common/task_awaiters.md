<a id="task-awaiters"></a>

# task_awaiters



**Header:** [include/common/task_awaiters.h](../../../../include/common/task_awaiters.h)

The yield and sleep operations supported by doba's tasks. Tasks can also
await child tasks; see [task](task.md).

Use them inside a task adopted by `task_execution` or the HTTP engine. Their
suspension hooks require the scheduler installed by that owner; constructing
an awaiter alone does not register work with a thread or transport.

<a id="function-yield"></a>

## yield

```cpp
yield_awaiter yield() noexcept;
```

Suspends the task and marks its execution owner ready for another turn.
It does not resume the task recursively.

<a id="function-sleep-for"></a>

## sleep_for

```cpp
sleep_awaiter sleep_for(std::chrono::steady_clock::duration duration) noexcept;
```

A positive duration suspends the task until the reported deadline.
Zero or negative durations continue in the same turn. Deadlines that would
overflow are clamped to steady_clock::time_point::max().

<a id="type-yield-awaiter"></a>

## yield_awaiter

Declared in [yield_awaiter.h](../../../../include/common/yield_awaiter.h).
await_ready returns false, await_suspend marks the execution owner ready,
and await_resume does nothing.

<a id="type-sleep-awaiter"></a>

## sleep_awaiter

Declared in [sleep_awaiter.h](../../../../include/common/sleep_awaiter.h).
Stores the requested duration. await_ready handles nonpositive durations;
await_suspend records the deadline, and await_resume does nothing.
