<a id="task-scheduler"></a>

# task_scheduler



**Header:** [include/common/task_scheduler.h](../../../../include/common/task_scheduler.h)

Connects yield and sleep to their task_execution owner.

<a id="type-task-scheduler"></a>

## task_scheduler

```cpp
struct task_scheduler {
  void* owner = nullptr;
  void (*suspend)(void*, std::coroutine_handle<>,
                   std::chrono::steady_clock::time_point,
                   bool sleeping) noexcept = nullptr;
};
```

task_execution installs the suspension hook before the first resume.
suspend receives the owner, the suspended handle, a deadline and a sleeping flag.
When sleeping is false, the deadline is ignored and another processing turn is
requested. When true, the owner waits until the deadline. Separate scalar
arguments avoid a temporary optional object in the suspension call. The handle
can belong to an awaited child task.
The execution owner must resume that handle when it becomes eligible while
retaining ownership and completion checks on the root task. Advanced owners
that installed the former post/schedule callbacks must migrate to this hook.
The hook runs inside the current resume call and receives the owner's address.
It must not throw. The built-in hook only publishes state; it does not allocate
or invoke application code.
