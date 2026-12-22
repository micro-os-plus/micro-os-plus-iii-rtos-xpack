# The POSIX layer — plan

Status: proposal, written on 2026-12-22, not yet accepted. It is written against
`rtos` `7b9c75ee`, after the corrections of
[POSIX-COMPATIBILITY-REVIEW-1.md](POSIX-COMPATIBILITY-REVIEW-1.md).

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

Proposed, to be confirmed:

- **The scope is the minimal real-time profile PSE51** of IEEE Std 1003.13 (see
  "Scope"). That standard was not consulted; the list of functions must be
  checked against it before the work begins.
- **The release is 8.1.0 or later**, not 8.0.0, which waits for the new ports
  (see the plan of the new architectures). The layer is optional, so it does not
  change the files of the existing projects.

## What the core already provides

The corrections of the review gave the layer the internal functions that it
needs, so it does not need new changes in the core, except where "Gaps" says
otherwise:

| Need of the layer                                       | In the core                                                             | Review |
| ------------------------------------------------------- | ----------------------------------------------------------------------- | ------ |
| a mutex whose `lock()` is not interrupted               | the attribute `mx_interruptible`                                        | #5     |
| absolute timeouts, on any clock                         | `lock_until()`, `wait_until()`, `send_until()`, and the others          | #9     |
| robust mutexes, `EOWNERDEAD`, `consistent()`            | corrected                                                               | #1     |
| the wait of a condition variable returns with the mutex | corrected                                                               | #6     |
| the assigned priority, for `pthread_getschedparam()`    | `thread::priority_assigned()`                                           | #19    |
| a timer with a first expiration, and an interval        | `timer::start (first, interval)`                                        | #24    |
| a priority ceiling that is not interrupted              | `prio_ceiling (prio, old)`                                              | #15    |
| threads that outlive their parent                       | the children move to the top list                                       | #16    |
| the check of the buffer size of `mq_receive()`          | `EMSGSIZE`; the layer keeps the message length in front of each message | #2     |
| the order of the threads of the same priority           | `SCHED_FIFO` and `SCHED_RR`                                             | #10    |
| cancellation                                            | `thread::cancel()` removed; the layer uses `interrupt()`                | #7     |

## Scope

Proposed, the PSE51 profile; the classes of functions are:

- **threads:** `pthread_create()`, `pthread_join()`, `pthread_detach()`,
  `pthread_exit()`, `pthread_self()`, `pthread_equal()`, `pthread_once()`, the
  thread attributes, `pthread_setschedparam()`, `pthread_getschedparam()`,
  `pthread_setschedprio()`, `pthread_yield()` (as `sched_yield()`), and the
  thread-specific data (`pthread_key_*`);
- **mutexes:** the types (normal, errorcheck, recursive), the protocols (none,
  inherit, protect), the robustness, and the priority ceiling;
- **condition variables, barriers, read-write locks, and spinlocks;**
- **semaphores:** named, if a name space is accepted, and unnamed;
- **message queues**, with the priorities;
- **clocks and timers:** `clock_gettime()`, `clock_settime()`, `clock_getres()`,
  `clock_nanosleep()`, `nanosleep()`, and `timer_*`;
- **the scheduling functions:** `sched_get_priority_min()` and
  `sched_get_priority_max()`.

Not included: processes, signals, `fork()`, `exec()`, asynchronous cancellation,
and the process-shared attributes (which return `ENOTSUP`).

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
  `sched.h`, and the additions to `time.h`) go in the existing folder
  `include/cmsis-plus/posix/`, which already holds the POSIX headers missing
  from newlib (`dirent.h`, `termios.h`, `sys/socket.h`, and the others); they
  follow the pattern of `dirent.h`, which forwards to the header of the
  toolchain with `#include_next` when `_POSIX_VERSION` is defined (see "The
  include path");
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

- the headers of `include/cmsis-plus/posix/` define the standard types as the
  prefixed ones (`typedef __posix_pthread_mutex_t pthread_mutex_t;`), declare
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

The folder `include/cmsis-plus/posix/` is not on the public include path
(`publicIncludeFolders` of `xcdl-package.jsonc` lists only `include` and
`include/cmsis-plus/legacy`). The sources of the RTOS include its headers by the
full path (`<cmsis-plus/posix/sys/uio.h>`), and an application that includes
`<dirent.h>` gets the header of the toolchain, so the standard names reach the
layer only if the folder is added to the include path. To keep the existing
applications unchanged:

- the folder is not added to `publicIncludeFolders`, since it would change
  `<dirent.h>` and `<sys/socket.h>` for every application;
- it is added only for the applications that enable `OS_INCLUDE_POSIX_LAYER`, by
  the project, or by an option of the generated CMake files (to be checked);
- the new headers forward to those of the toolchain with `#include_next` when
  the layer is not enabled, as `dirent.h` does.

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
  list kept in the object of the layer. The asynchronous mode is not supported.

## Gaps

To be checked before the work begins; a gap that needs a change in the core must
be decided with the plan of 8.0.0:

- whether the core has a per-thread slot for the thread-specific data
  (`pthread_key_*`), or the layer keeps a table indexed by the identifier of the
  thread;
- whether `errno` is thread-specific on all the ports (newlib reentrancy, and
  the POSIX port);
- the names of the semaphores and of the message queues (`sem_open()` and
  `mq_open()`) need a name space; if it is not accepted, only the unnamed
  semaphores are provided;
- the `timer_*()` functions with signal notification are not supported; the
  notification is by thread (`SIGEV_THREAD`), with a thread of the layer.

## Phases

1. **The structure.** The folders, the macro, the types, the remapping header,
   and the first function (`pthread_mutex_*`), with their tests on the host and
   on QEMU. This checks the structure before the rest depends on it.
2. **Threads and the synchronisation objects:** the thread functions, the
   mutexes, the condition variables, and `pthread_once()`.
3. **Semaphores, message queues, clocks, and timers**, with the translations of
   the time and of the error codes.
4. **The objects without a core equivalent**, built from mutexes and condition
   variables: barriers, read-write locks, spinlocks, and the thread-specific
   data.
5. **Cancellation.**

Each phase ends with the tests of the host and of the 12 QEMU configurations,
and with the update of the review and of this plan.

## Tests

- a test for each function: the success, each error that POSIX lists, and the
  order of the waiters; they are added to the `unit` test of the tests package,
  or to a new test application, `posix-layer`, in the same package;
- the Open POSIX Test Suite is a possible source of tests; its licence and the
  fit with these platforms were not checked;
- the host builds use `posix-layer/redefinitions.h`; the cross builds use the
  the headers of `include/cmsis-plus/posix/` and the aliases;
- the negative checks of the review (a test that fails without the function)
  apply to each phase.

## Not checked

- the standard IEEE Std 1003.13, and the exact function list of PSE51;
- the headers of newlib for `arm-none-eabi`: whether it defines
  `pthread_mutex_t` and the other types, and under which conditions (for example
  `_POSIX_THREADS`); this decides the order of the include folders for the
  headers of `include/cmsis-plus/posix/`, and whether other headers of newlib
  that use these types must be changed;
- whether any project, or test platform, already adds `include/cmsis-plus/posix`
  to the include path; how it is added only when the layer is enabled, by the
  generated CMake files;
- whether `_POSIX_VERSION` is defined by the toolchains and the hosts for which
  the `#include_next` pattern of `dirent.h` is used;
- the Open POSIX Test Suite;
- the footprint of the layer, which must not affect the applications that do not
  enable it.
