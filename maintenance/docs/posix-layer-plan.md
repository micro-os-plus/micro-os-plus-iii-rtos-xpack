# The POSIX layer — plan

Status: proposal, written on 2026-12-22, and updated on 2026-12-23 with the
function mapping; not yet accepted as a whole. It is on the branch
`development-8.1-posix`, written against `rtos` `b4c93e8b`, after the
corrections of
[POSIX-COMPATIBILITY-REVIEW-1.md](POSIX-COMPATIBILITY-REVIEW-1.md). The
functions of the subset, and what each one needs, are in
[posix-layer-mapping.md](posix-layer-mapping.md).

The layer is a set of C functions, with the names and the types of POSIX
(`pthread_*`, `sem_*`, `mq_*`, `clock_*`, `timer_*`, and `sched_*`), written on
top of the public API of the RTOS. It does not replace the C++ API, and the core
does not depend on it.

## Decisions

Made by the user:

- **The layer is added to the IIIe RTOS package**, not to a separate package.
  The rule of not adding source files applies to the existing functionality
  only; the new functionality may add new files, which are listed in
  `xcdl-package.jsonc`.
- **The structure is prefixed**: the functions and the types of the layer have
  prefixed names; the standard names are provided only where there is no host C
  library, as the POSIX I/O layer already does (see "Structure").
- **The layer is for 8.1.0**, and is developed on a separate branch,
  `development-8.1-posix`, based on `xpack-development`, to be merged into
  `development-8.1`.
- **The scope is a subset of the minimal realtime profile PSE51** of IEEE
  1003.13 (see "Scope"), and the function mapping was done first.
- **`SCHED_FIFO` is accepted and runs as `SCHED_RR`**: the core keeps its one
  policy, with no new flag in `thread`; `pthread_attr_setschedpolicy()` and
  `pthread_setschedparam()` accept both, and the functions that read the policy
  return `SCHED_RR`. A program that needs the absence of a time slice must use
  different priorities, and the documentation of the layer must say so.
- **The first tests are on the host**, with the remapping header, before QEMU.

Proposed, to be confirmed:

- **Signals are not in the first version**, although PSE51 requires them (see
  "Scope"), so the layer does not claim conformance to the profile.

## What the core already provides

The corrections of the review gave the layer the internal functions that it
needs, so it does not need new changes in the core, except where "Gaps" says
otherwise:

| Need of the layer                                       | In the core                                                                     | Review |
| ------------------------------------------------------- | ------------------------------------------------------------------------------- | ------ |
| a mutex whose `lock()` is not interrupted               | the attribute `mx_interruptible`                                                | #5     |
| absolute timeouts, on any clock                         | `lock_until()`, `wait_until()`, `send_until()`, and the others                  | #9     |
| robust mutexes, `EOWNERDEAD`, `consistent()`            | corrected                                                                       | #1     |
| the wait of a condition variable returns with the mutex | corrected                                                                       | #6     |
| the assigned priority, for `pthread_getschedparam()`    | `thread::priority_assigned()`                                                   | #19    |
| a timer with a first expiration, and an interval        | `timer::start (first, interval)`                                                | #24    |
| a priority ceiling that is not interrupted              | `prio_ceiling (prio, old)`                                                      | #15    |
| threads that outlive their parent                       | the children move to the top list                                               | #16    |
| the check of the buffer size of `mq_receive()`          | `EMSGSIZE`; the layer keeps the message length in front of each message         | #2     |
| the order of the threads of the same priority           | the order required for `SCHED_FIFO` and `SCHED_RR`; one policy, the round robin | #10    |
| cancellation                                            | `thread::cancel()` removed; the layer uses `interrupt()`                        | #7     |

## Scope

The subset of the minimal realtime profile PSE51 (IEEE 1003.13, the draft D2.1
of February 2003, Section 6), less what the RTOS does not provide, plus the
extras. The profile is a single implicit process with several threads, no file
system and no user interaction; it requires these units of functionality and
options:

- `POSIX_C_LANG_JUMP`, `POSIX_C_LANG_SUPPORT`, `POSIX_C_LIB_EXT`,
  `POSIX_DEVICE_IO`, `POSIX_FILE_LOCKING`, `POSIX_PRIORITY_RANGES`,
  `POSIX_SIGNALS`, `POSIX_SINGLE_PROCESS`, `POSIX_THREADS_BASE`,
  `XSI_THREAD_MUTEX_EXT`, and `XSI_THREADS_EXT`;
- `_POSIX_CLOCK_SELECTION`, `_POSIX_MONOTONIC_CLOCK`, `_POSIX_TIMEOUTS`,
  `_POSIX_TIMERS`, `_POSIX_SEMAPHORES`, `_POSIX_REALTIME_SIGNALS`, the thread
  options (stack address and size, priority scheduling, priority inheritance and
  ceiling, CPU time, and the sporadic server), memory locking, shared memory
  objects, `_POSIX_SYNCHRONIZED_IO`, and `_POSIX_FSYNC`;
- at least 64 timers, 16 real-time signals, and 31 distinct priorities of
  `SCHED_RR` (the RTOS has 256 priorities); and a way to configure a scheduling
  allocation domain of size one, which matters for SMP.

The function mapping gives, for each function, whether it is a direct call of
the RTOS, is written in the layer, needs a decision of the core, comes from the
toolchain, or is not provided.

**The layer provides:** the threads, with cancellation and thread-specific data;
the mutexes with the three protocols, the types, and the robustness; the
condition variables; the unnamed semaphores; the clocks, `nanosleep()`, and the
timers, with the notification by thread; the scheduling functions; and the
trivial memory locking. The devices and the stdio are those of the POSIX I/O
layer and of newlib.

**The layer does not provide, in the first version:**

- **signals** (`POSIX_SIGNALS`, `_POSIX_REALTIME_SIGNALS`), which PSE51
  requires; `SIGEV_SIGNAL`, `pthread_kill()`, and `pthread_sigmask()` are
  missing, and the functions on signal sets are the only ones that can be
  written without them;
- the **sporadic server** (`SCHED_SPORADIC`), which the draft requires;
- the **shared memory objects** (`shm_open()`, `mmap()`);
- the **named objects** (`sem_open()`, `sem_close()`, `sem_unlink()`, and, since
  `mq_open()` is the only way to create a queue, all the `mq_*` functions),
  deferred: see "Gaps";
- processes, `fork()`, `exec()`, asynchronous cancellation, and the
  process-shared attributes (which return `ENOTSUP`).

**Extras, which PSE51 does not require:** the message queues (required by the
1998 edition, dropped from the 2003 draft), the barriers, the read-write locks,
and the spin locks.

## Structure

### Files

New files, in new folders, and listed in `xcdl-package.jsonc` (see the `xcdl`
skill); the existing files are not changed:

- `include/cmsis-plus/posix-layer/` - the layer headers: the types, the
  declarations of the prefixed functions, the constants, and the remapping
  header for the tests;
- `include/cmsis-plus/posix-layer/aliases/` - the headers with the weak aliases,
  as `c-syscalls-aliases-standard.h` of the POSIX I/O;
- `src/posix-layer/` - one source file for each class of functions
  (`pthread-thread.cpp`, `pthread-mutex.cpp`, `pthread-cond.cpp`, and so on);
- the headers with the standard names (`pthread.h`, `semaphore.h`, `mqueue.h`,
  `sched.h`, the additions to `time.h`, and a replacement of
  `sys/_pthreadtypes.h`, see "Newlib") go in
  `include/cmsis-plus/posix-layer/standard/`, a folder of their own, not in
  `include/cmsis-plus/posix/` as first decided: that folder holds replacements
  of newlib headers (`sys/select.h`, `sys/socket.h`, and others) that break the
  headers of newlib when the folder is on the include path (found in phase 1:
  `fd_set`, `mode_t`, and `pid_t` were no longer defined); the new headers
  forward to the header of the toolchain with `#include_next` when the layer is
  not enabled (see "The include path");
- the layer is enabled by a macro, `OS_INCLUDE_POSIX_LAYER`, with a default of
  `false`.

### Prefixed names

As the POSIX I/O layer, which prefixes its C functions with `__posix_` (see
`src/posix-io/c-syscalls-posix.cpp`), and defines the standard names as weak
aliases only for the embedded environments with a hosted C library:

- the **functions** are defined once, with the prefix `__posix_`, as
  `extern "C"` functions, in the source files of the layer;
- the **types** are prefixed in the same way (`__posix_pthread_mutex_t`), and
  are built on the opaque structures of the C API, which already have size
  checks (`os_mutex_t`, `os_thread_t`, and the others in `os-c-decls.h`), since
  the types of a host C library have other sizes;
- the **constants** are prefixed (`__POSIX_PTHREAD_CREATE_DETACHED`), since
  their values may differ from those of the host.

Each function translates the result of the core to the POSIX one, for example:

```cpp
extern "C" int
__posix_pthread_mutex_trylock (__posix_pthread_mutex_t* mutex)
{
  result_t res = as_mutex (mutex).try_lock ();
  // The core returns EWOULDBLOCK; POSIX requires EBUSY.
  return (res == EWOULDBLOCK) ? EBUSY : res;
}
```

### The cross builds

- the headers of `include/cmsis-plus/posix-layer/standard/` define the standard
  types as the prefixed ones (`typedef __posix_pthread_mutex_t pthread_mutex_t;`), declare
  the standard names, and define the constants and the initialisers;
- the alias headers, included at the end of the source files, define the
  standard names as weak aliases of the prefixed functions, so that an
  application, or a C library, may replace them.

### The host builds

The synthetic POSIX port runs on macOS and GNU/Linux, whose C libraries define
the standard names, so the aliases are not used, and the headers of
`include/cmsis-plus/posix/` must forward to those of the host, or not be on the
include path:

- the layer is linked with the prefixed names only;
- the tests of the layer include `posix-layer/redefinitions.h` after the host
  headers, which defines the standard names, the types, the constants, and the
  initialisers as the prefixed ones:

  ```cpp
  #define pthread_mutex_t __posix_pthread_mutex_t
  #define pthread_mutex_trylock __posix_pthread_mutex_trylock
  #define PTHREAD_MUTEX_INITIALIZER __POSIX_PTHREAD_MUTEX_INITIALIZER
  ```

  so a test written with the standard names compiles against the layer.

The costs of this structure:

- every constant and initialiser needs a prefixed name, and a mistake, such as a
  missing one, uses the host value silently;
- the remapping header must come after all the headers that include
  `<pthread.h>`; the C++ library headers include it indirectly;
- the host tests do not test the headers of `include/cmsis-plus/posix/`, which
  are tested only on QEMU;
- the names with a double underscore are reserved for the implementation, as in
  the POSIX I/O layer.

### The include path

Phase 1 showed that the folder `include/cmsis-plus/posix/` cannot be on the
include path (see "Files"); the rest of this section is about the folder
`include/cmsis-plus/posix-layer/standard/` that replaced it. The folder
`include/cmsis-plus/posix/` is not on the public include path
(`publicIncludeFolders` of `xcdl-package.jsonc` lists only `include` and
`include/cmsis-plus/legacy`). The sources of the RTOS include its headers by the
full path (`<cmsis-plus/posix/sys/uio.h>`), and an application that includes
`<dirent.h>` gets the header of the toolchain, so the standard names reach the
layer only if the folder is added to the include path. To keep the existing
applications unchanged:

- the folder is not added to `publicIncludeFolders`, since it would change
  `<dirent.h>` and `<sys/socket.h>` for every application;
- it is added only for the applications that use the layer: it is the include
  folder of a separate xcdl component of the RTOS package,
  `micro-os-plus.iii.rtos.posix-layer-standard` (CMake target
  `micro-os-plus::iii-rtos-posix-layer-standard`), on which the application, or
  the test, depends; the test platforms are not changed;
- on a host the headers also forward to those of the host, since the tests use
  `posix-layer/redefinitions.h` there, so a host build may depend on the
  component too;
- the new headers forward to those of the toolchain with `#include_next` when
  the layer is not enabled, as `dirent.h` does.

### Newlib

Checked with `arm-none-eabi-g++` 11.2.1 and 15.2.1, with the flags of the tests
(`-std=c++20 -D_GNU_SOURCE -D_POSIX_C_SOURCE=200809L`):

- `<pthread.h>` declares no function: the declarations are guarded by
  `_POSIX_THREADS`, which newlib defines only for RTEMS and XMK, and none of the
  `_POSIX_*` option macros is defined for this toolchain; the same applies to
  the timer functions of `<time.h>` (`_POSIX_TIMERS`, `_POSIX_CLOCK_SELECTION`);
- the types exist: with `__POSIX_VISIBLE` of 199506 or more,
  `sys/_pthreadtypes.h` defines `pthread_t`, `pthread_mutex_t`,
  `pthread_cond_t`, and the others as 32-bit integers, and `<sys/types.h>`
  includes it, so the types of the layer would conflict with them in any file
  that includes `<sys/types.h>`;
- there is no `<semaphore.h>` and no `<mqueue.h>`;
- `libc.a` defines none of the `pthread_*`, `sem_*`, `mq_*`, `timer_*`,
  `clock_*`, `nanosleep()`, or `sched_*` functions, so there is no clash when
  linking.

So the headers of `include/cmsis-plus/posix/` must:

- replace `sys/_pthreadtypes.h`, with the types of the layer, so that every path
  that reaches them finds the same definitions (the folder must come before the
  toolchain headers on the include path);
- define the option macros of the functions that the layer provides
  (`_POSIX_THREADS`, `_POSIX_TIMERS`, `_POSIX_SEMAPHORES`, and the others), so
  that the standard headers declare them, but only when the layer is enabled;
- add `<semaphore.h>` and `<mqueue.h>`.

Not checked: clang with newlib, and the toolchains between those two versions.

## The translations

The differences that the layer handles, from the review (the numbers are those
of the review):

| Finding | The layer                                                                    |
| ------- | ---------------------------------------------------------------------------- |
| #13     | returns `EBUSY` for `EWOULDBLOCK`, from the `try_*()` functions              |
| #14     | does not return `ENOTRECOVERABLE` from `unlock()` of a healthy mutex         |
| #15     | tests the protocol before it calls `prio_ceiling()`, and returns `EINVAL`    |
| #17     | frees the thread objects (see "Threads")                                     |
| #18     | validates the arguments, and allocates the memory, before the constructors   |
| #20     | returns `EOVERFLOW` from `sem_post()` at the maximum                         |
| #21     | adds one tick to the relative sleeps and timeouts                            |
| #22     | computes `CLOCK_REALTIME` from `sysclock`, plus an offset kept as `timespec` |
| #23     | returns zero from a completed sleep, and the remaining time after `EINTR`    |
| #24     | ignores `EAGAIN` from `stop()` of a stopped timer                            |
| #37     | sets the mutex protocol explicitly (the core default is `inherit`)           |
| #38     | sets the attributes explicitly, where the defaults differ                    |
| #39     | converts `timespec` to the ticks and to the absolute time stamps             |

## Threads

- `pthread_create()` allocates the `thread` object, and its stack when the
  attributes do not give one, then constructs the thread; the wrapper of the
  thread function calls the function of the application, and, when it returns,
  stores the value for `pthread_join()`.
- The wrapper puts its object on a free list when the thread ends. The next
  `pthread_create()`, or a reaper of low priority, frees the objects whose
  `state()` is `destroyed`. The core already destroys the terminated threads and
  frees the stack that it allocated, in the idle thread (#17).
- `pthread_detach()` calls `detach()`; a detached thread frees its object
  through the same list.
- Cancellation is deferred: `pthread_cancel()` sets a flag and calls
  `interrupt()`; the cancellation points are the functions that block, and
  `pthread_testcancel()`. The cleanup handlers (`pthread_cleanup_push()`) are a
  list kept in the object of the layer. The asynchronous mode is not supported
  (see "Cancellation in other systems").

### Cancellation in other systems

Read in the sources of the main branches, on 2026-12-23:

- **NuttX** (`sched/pthread/pthread_cancel.c`, `sched/task/task_cancelpt.c`):
  deferred and asynchronous. With `CONFIG_CANCELLATION_POINTS`, each function of
  the POSIX list (`sem_wait()`, `pthread_cond_wait()`, `pthread_join()`,
  `mq_receive()`, `poll()`, `read()`, and the others) calls
  `enter_cancellation_point()` and `leave_cancellation_point()`, which keep a
  nesting count in the TLS of the thread. `pthread_cancel()` marks the request
  as pending, and, if the thread waits inside a cancellation point, the kernel
  ends the wait (semaphore, signal, event, message queue) with `ECANCELED`; the
  thread ends when it leaves the point. The asynchronous mode is acted by the
  caller, which runs the cleanup handlers of the target and terminates it. The
  mechanism is the one of the prototype of the review;
- **Zephyr** (`subsys/portability/posix/options/pthread.c`): `pthread_cancel()`
  sets `cancelpending`; in the deferred mode it takes effect only in
  `pthread_testcancel()`, since none of `cond.c`, `semaphore.c`, and `sleep.c`
  checks the request, so the blocking functions are not cancellation points; in
  the asynchronous mode the caller finalises the target (cleanup handlers, then
  the destructors of the keys) and the target is aborted. The cleanup handlers
  are nodes of three words on the stack of the caller, linked in a list of the
  thread (`__z_pthread_cleanup_push()`);
- **RTEMS** (`cpukit/posix/src/cancel.c` and the neighbours): the state and the
  type are bits of the thread life of the score (`THREAD_LIFE_PROTECTED`,
  `THREAD_LIFE_CHANGE_DEFERRED`); `pthread_cancel()` asks the score to
  terminate the thread, which runs the cleanup handlers (a list in the thread
  control block, nodes on the stack) and the user extensions; the sources of
  `pthread_cond_wait()`, `sem_timedwait()`, `nanosleep()`, and `pthread_join()`
  contain nothing about cancellation, so `pthread_testcancel()` seems to be the
  only point of the deferred mode (not checked in the score);
- **ESP-IDF:** `pthread_cancel()` returns `ENOSYS` (from its documentation, not
  from the sources).

All three support the asynchronous mode, by terminating the target from another
thread, which is only safe if the target runs no function that is not
async-cancel-safe, and the cleanup handlers then run in the context of the
caller (NuttX, Zephyr). Only NuttX makes the blocking functions cancellation
points, as POSIX requires; the other two reduce the deferred mode to
`pthread_testcancel()`. A cleanup handler is a node on the stack of the caller
in all of them, which the macros of `pthread_cleanup_push()` and
`pthread_cleanup_pop()` declare; this is the design chosen for step 1 of
phase 5.

## Gaps

From the mapping; a gap that needs a change in the core must be decided with the
plan of 8.0.0, or wait for 8.1.0:

- **`pthread_mutex_trylock()`:** the core reports a busy mutex with
  `EWOULDBLOCK`, which equals `EAGAIN` on newlib and on the hosts, so the layer
  translates it to `EBUSY`, and the overflow of the count of a recursive mutex,
  for which POSIX requires `EAGAIN`, is also reported as `EBUSY`;
- **the size of the mutex storage:** the type of the layer cannot include the C
  API declarations, since newlib includes `<sys/_pthreadtypes.h>` from
  `<sys/types.h>`, which they include themselves, so the storage is a number of
  pointer-sized words (`OS_INTEGER_POSIX_LAYER_MUTEX_STORAGE_WORDS`, 16 by
  default), checked by a `static_assert` in the sources;
- **`pthread_mutex_consistent()`:** the core asserts, in the debug builds, that
  the mutex is robust and inconsistent, instead of only returning `EINVAL`, so
  the layer tests both conditions first; the second one needed the new public
  `mutex::is_consistent()`, the only change of the core made for the layer so
  far;
- **the priorities:** the priorities of the layer are the values of the core
  (`__POSIX_SCHED_PRIORITY_MIN` is `thread::priority::lowest`, and
  `__POSIX_SCHED_PRIORITY_MAX` is `thread::priority::highest`, checked by
  `static_assert`), which the `sched_*` functions will also use;
- **the thread identifier:** `pthread_t` is the address of a record of the layer,
  so that it can hold a pointer on the 64-bit ports, and the replacement of
  `sys/_pthreadtypes.h` redefines it, as the other types; the record of a
  thread that the layer did not create (the main thread) is created at the first
  `pthread_self()`, and never released;
- **the release of the detached threads:** the core has no hook at the end of a
  thread, and the thread cannot free itself, so the record, the thread object,
  and the stack of a detached thread are released by the first call of
  `pthread_create()`, `pthread_join()`, or `pthread_detach()` that follows its
  termination;
- **the thread attributes:** `pthread_attr_setstack()` is supported;
  `pthread_attr_setstackaddr()`, obsolescent, is not; the guard size is always
  zero, and `pthread_attr_setguardsize()` accepts only zero; the default of
  `inheritsched` is `PTHREAD_INHERIT_SCHED`;
- **`pthread_atfork()`:** accepts the handlers and ignores them, since there is
  no `fork()`;
- **`pthread_exit()`:** runs the cleanup handlers, then the destructors of the
  keys; `pthread_cancel()` fails with `ENOTSUP` for the threads that the layer
  did not create (for example the main thread), since they have no record;
- **the scheduling policy:** decided: `SCHED_FIFO` is accepted and runs as
  `SCHED_RR` (see the decisions);
- **`timer_gettime()`:** the core has no remaining time of a timer; the record
  of the layer keeps the time stamp of the next expiration, updated by the core
  timer function, and the remaining time is computed from it;
- **the thread-specific data:** the core has no slot, except `errno`, which is
  thread-specific (`thread::__errno()`); the layer keeps a global table of
  `OS_INTEGER_POSIX_LAYER_KEYS_MAX` keys (16 by default, less than the 128
  required by POSIX), and a table of values in the record of each thread, with
  a sequence number so that the values of a deleted key are ignored; the
  destructors run, up to four rounds, when the start routine returns and in
  `pthread_exit()`; the key destructors do not run for a thread that terminates
  by other means, such as the main thread;
- **the barriers and the read-write locks:** their objects (a mutex, a condition
  variable, and counters) are allocated with `new` by the `init` function, or
  by the first use of a static initialiser, and deleted by `destroy`, so the
  opaque type holds only a pointer; the read-write locks prefer the writers, and
  do not check the owner of a write lock at unlock; the spin locks are a flag
  tested with the interrupts disabled, and yield the processor while waiting;
- **`nanosleep()`, `clock_nanosleep()`:** one tick is added to the sleep of the
  core, which can be one tick short; the functions are not interrupted by
  signals, so `EINTR` is returned only if the core reports it;
- **the names of the semaphores and of the message queues** (`sem_open()`,
  `mq_open()`): decided, on 2026-12-23, to defer them. A name is useful to find
  an object from another process; in a single program the pointer of the object
  does the same, and `sem_init()` covers the semaphores. POSIX has no unnamed
  message queue, so the `mq_*` functions are not provided either; they are an
  extra, not required by PSE51. The design, if they are accepted later: a
  registry in the layer, as in Zephyr (a list under a lock, a reference count,
  and unlinking that clears the name; NuttX uses the inodes of its pseudo file
  system, RTEMS its table of objects); a class derived from the core object,
  with a node of `utils::double_list_links`, the reference count, and the name
  in the same allocation, without changes to the core (a global list of
  semaphores and a count in the core would change the size of the C structures,
  and cost every semaphore); a descriptor for each open of a queue, since
  `O_NONBLOCK` belongs to the open description. It can be added without
  changing any released function;
- **the timer notification** is by thread (`SIGEV_THREAD`), or none
  (`SIGEV_NONE`, also used for a null `sigevent`); `SIGEV_SIGNAL` is not
  supported, since there are no signals; the callback of a core timer runs in
  the interrupt of the system clock, so it only counts the expiration and posts
  a semaphore, and one thread of the layer, created at the first timer with
  `SIGEV_THREAD` and running at the priority `high`, calls the functions of the
  application, one at a time; the overrun count is the number of expirations
  that were not yet notified, less one;
- **`sysconf()`, `fdatasync()`:** whether newlib or the POSIX I/O layer provides
  them;
- **the stubs** (`pthread_atfork()`, the guard size): a function that accepts
  the call, or `ENOSYS` and `ENOTSUP`;
- **SMP (8.2.0):** PSE51 requires a scheduling allocation domain of size one,
  which a single core satisfies, and a way to configure it with several cores.

## Phases

1. **The structure.** The folders, the macro, the replacement of
   `sys/_pthreadtypes.h`, the option macros, the types, the remapping header,
   and the first function (`pthread_mutex_*`), with their tests on the host and
   on QEMU. This checks the structure, and the include path, before the rest
   depends on it.
2. **Threads and the synchronisation objects:** the thread functions, the
   mutexes and their attributes, the condition variables, and `pthread_once()`.
3. **Semaphores, clocks, and timers**, with the translations of the time and of
   the error codes, and the `sched_*` functions.
4. **The objects without a core equivalent**, built from mutexes and condition
   variables: the thread-specific data, and, as extras, the barriers, the
   read-write locks, the spin locks, and the message queues.
5. **Cancellation.**
6. **Later, if accepted:** the signals, the named objects, and the shared
   memory.

Status: phases 1 to 3 are implemented, phase 4 except the message queues,
which are deferred with the named objects (see "Gaps"), and
phase 5 (the cleanup handlers and the deferred cancellation; the asynchronous
type is not supported).

Each phase ends with the tests of the host and of the 12 QEMU configurations,
and with the update of the review, of the mapping, and of this plan.

## Tests

- a test for each function: the success, each error that POSIX lists, and the
  order of the waiters; they are added to the `unit` test of the tests package,
  or to a new test application, `posix-layer`, in the same package;
- the Open POSIX Test Suite is a possible source of tests; its licence and the
  fit with these platforms were not checked;
- the host builds use `posix-layer/redefinitions.h`; the cross builds use the
  headers of `include/cmsis-plus/posix/` and the aliases;
- the negative checks of the review (a test that fails without the function)
  apply to each phase.

## Not checked

- the published IEEE Std 1003.13-2003; the mapping uses the unapproved draft
  D2.1;
- where the functions of `XSI_THREADS_EXT` and `POSIX_PRIORITY_RANGES` are in
  Issue 8, which no longer lists these groups;
- clang with newlib, and the toolchains between 11.2.1 and 15.2.1;
- whether any project, or test platform, already adds `include/cmsis-plus/posix`
  to the include path; how it is added only when the layer is enabled, by the
  generated CMake files;
- whether `_POSIX_VERSION` is defined by the toolchains and the hosts for which
  the `#include_next` pattern of `dirent.h` is used;
- the Open POSIX Test Suite;
- the footprint of the layer, which must not affect the applications that do not
  enable it.
