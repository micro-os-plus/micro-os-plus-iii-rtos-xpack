/*
 * This file is part of the µOS++ project (https://micro-os-plus.github.io/).
 * Copyright (c) 2026 Liviu Ionescu. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose is hereby granted, under the terms of the MIT license.
 *
 * If a copy of the license was not distributed with this file, it can be
 * obtained from https://opensource.org/licenses/mit.
 */

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

#include <cmsis-plus/posix-layer/sched.h>
#include <cmsis-plus/posix-layer/time.h>
#include <cmsis-plus/rtos/os.h>

#include <cerrno>

// ----------------------------------------------------------------------------

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
#pragma clang diagnostic ignored "-Wpadded"
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#endif // defined(__clang__)

// ----------------------------------------------------------------------------

#if defined(__GNUC__) && !defined(__clang__) // GCC only.
// The casts are needed where the types have other sizes (32-bit targets).
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif // defined(__GNUC__) && !defined(__clang__)

// ----------------------------------------------------------------------------

using namespace os;

// ----------------------------------------------------------------------------

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wreserved-macro-identifier"
#elif defined(__GNUC__) // GCC only, since Clang is handled above.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#endif // defined(__clang__)

extern "C"
{
  /**
   * @brief Yield the processor.
   * @retval 0 Always.
   *
   * @details
   * The calling thread goes to the end of the list of the ready threads
   * of its priority. Cannot be invoked from interrupt handlers.
   */
  int
  __posix_sched_yield (void)
  {
    rtos::this_thread::yield ();
    return 0;
  }

  /**
   * @brief Get the largest priority of a policy.
   * @param [in] policy The policy, `SCHED_OTHER`, `SCHED_FIFO`, or
   *  `SCHED_RR`.
   * @return The priority, or `-1` with `errno` set to `EINVAL`.
   *
   * @details
   * The priorities are those of the core, so the range is much wider than
   * the 32 values that POSIX requires.
   */
  int
  __posix_sched_get_priority_max (int policy)
  {
    if (policy != __POSIX_SCHED_OTHER && policy != __POSIX_SCHED_FIFO
        && policy != __POSIX_SCHED_RR)
      {
        errno = EINVAL;
        return -1;
      }

    return __POSIX_SCHED_PRIORITY_MAX;
  }

  /**
   * @brief Get the smallest priority of a policy.
   * @param [in] policy The policy, `SCHED_OTHER`, `SCHED_FIFO`, or
   *  `SCHED_RR`.
   * @return The priority, or `-1` with `errno` set to `EINVAL`.
   */
  int
  __posix_sched_get_priority_min (int policy)
  {
    if (policy != __POSIX_SCHED_OTHER && policy != __POSIX_SCHED_FIFO
        && policy != __POSIX_SCHED_RR)
      {
        errno = EINVAL;
        return -1;
      }

    return __POSIX_SCHED_PRIORITY_MIN;
  }

  /**
   * @brief Get the time slice of the round robin policy.
   * @param [in] pid Must be zero, the calling process.
   * @param [out] interval Pointer where to store the time slice.
   * @retval 0 The time slice was stored.
   * @retval -1 `errno` is `EINVAL` if the pointer is null, or `ESRCH` if
   *  the process is not zero.
   *
   * @details
   * The time slice is one tick of the system clock.
   */
  int
  __posix_sched_rr_get_interval (pid_t pid, timespec* interval)
  {
    if (interval == nullptr)
      {
        errno = EINVAL;
        return -1;
      }

    if (pid != 0)
      {
        errno = ESRCH;
        return -1;
      }

    __posix_ticks_to_timespec (1, interval);
    return 0;
  }

  /**
   * @brief Lock a range of memory; not implemented.
   * @param [in] addr The start of the range.
   * @param [in] len The length of the range.
   * @retval -1 Always, with `errno` set to `ENOSYS`.
   */
  int
  __posix_mlock (const void* addr __attribute__ ((unused)),
                 size_t len __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief Unlock a range of memory; not implemented.
   * @param [in] addr The start of the range.
   * @param [in] len The length of the range.
   * @retval -1 Always, with `errno` set to `ENOSYS`.
   */
  int
  __posix_munlock (const void* addr __attribute__ ((unused)),
                   size_t len __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief Lock all the memory of the process; not implemented.
   * @param [in] flags `MCL_CURRENT` and/or `MCL_FUTURE`.
   * @retval -1 Always, with `errno` set to `ENOSYS`.
   */
  int
  __posix_mlockall (int flags __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief Unlock all the memory of the process; not implemented.
   * @retval -1 Always, with `errno` set to `ENOSYS`.
   */
  int
  __posix_munlockall (void)
  {
    errno = ENOSYS;
    return -1;
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/sched-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
