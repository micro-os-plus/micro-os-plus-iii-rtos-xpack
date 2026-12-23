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

#include <cmsis-plus/posix-layer/internal.h>
#include <cmsis-plus/posix-layer/time.h>
#include <cmsis-plus/rtos/os.h>

#include <cerrno>
#include <cstdint>
#include <limits>
#include <new>

// ----------------------------------------------------------------------------

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#pragma clang diagnostic ignored "-Wpadded"
#elif defined(__GNUC__) // GCC only, since Clang is handled above.
#pragma GCC diagnostic ignored "-Wpadded"
#endif // defined(__clang__)

// ----------------------------------------------------------------------------

#if defined(__GNUC__) && !defined(__clang__) // GCC only.
// The casts are needed where the types have other sizes (32-bit targets).
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif // defined(__GNUC__) && !defined(__clang__)

// ----------------------------------------------------------------------------

using namespace os;

namespace
{
  /**
   * @brief The record of a timer of the layer.
   *
   * @details
   * The identifier of the timer, `timer_t`, is the address of the record.
   * The core timer calls its function from the interrupt of the system
   * clock, where the application function of `SIGEV_THREAD` cannot run,
   * so the function only counts the expiration, and wakes up the
   * notification thread of the layer.
   */
  struct record
  {
    /** @brief The next record of the list. */
    record* next;
    /** @brief The core timer. */
    rtos::timer* object;
    /** @brief The function of the notification, or `nullptr`. */
    void (*function) (sigval);
    /** @brief The value passed to the function. */
    sigval value;
    /** @brief The expirations which were not notified yet. */
    volatile unsigned int pending;
    /** @brief The overrun count of the last notification. */
    volatile unsigned int overrun;
    /** @brief The time stamp of the next expiration, in ticks. */
    uint64_t deadline;
    /** @brief The interval of a periodic timer, in ticks; zero for once. */
    uint64_t interval;
    /** @brief The clock, `CLOCK_REALTIME` or `CLOCK_MONOTONIC`. */
    int clock_id;
    /** @brief True while the timer is armed. */
    volatile bool armed;
    /** @brief True while the function of the application runs. */
    volatile bool in_callback;
  };

  /** @brief The list of the records; protected by the scheduler lock. */
  record* timers = nullptr;

  /** @brief The storage of the semaphore which wakes up the thread. */
  alignas (rtos::semaphore) unsigned char notify_semaphore_storage[sizeof (
      rtos::semaphore)];

  /** @brief The semaphore of the notification thread, or `nullptr`. */
  rtos::semaphore* notify_semaphore = nullptr;

  /** @brief The notification thread, or `nullptr`. */
  rtos::thread* notify_thread = nullptr;

  /**
   * @brief The function of the core timers.
   * @param [in] args Pointer to the record.
   *
   * @details
   * Called from the interrupt of the system clock. It updates the time
   * of the next expiration, and, for `SIGEV_THREAD`, counts the
   * expiration and wakes up the notification thread.
   */
  void
  expired (rtos::timer::func_args_t args)
  {
    record* r = static_cast<record*> (args);
    if (r->interval != 0)
      {
        r->deadline += r->interval;
      }
    else
      {
        r->armed = false;
      }

    if (r->function != nullptr)
      {
        r->pending = r->pending + 1;
        notify_semaphore->post ();
      }
  }

  /**
   * @brief The function of the notification thread.
   * @return Never.
   *
   * @details
   * Calls the functions of the timers that expired, one at a time, so a
   * function that blocks delays the others.
   */
  void*
  notifier (void*)
  {
    for (;;)
      {
        notify_semaphore->wait ();

        for (;;)
          {
            record* r;
            unsigned int count = 0;
            {
              rtos::scheduler::critical_section cs;
              for (r = timers; r != nullptr; r = r->next)
                {
                  rtos::interrupts::critical_section ics;
                  if (r->pending != 0)
                    {
                      count = r->pending;
                      r->pending = 0;
                      r->in_callback = true;
                      break;
                    }
                }
            }

            if (r == nullptr)
              {
                break;
              }

            r->overrun = count - 1;
            r->function (r->value);
            r->in_callback = false;
          }
      }
  }

  /**
   * @brief Start the notification thread, if not started yet.
   */
  void
  start_notifier (void)
  {
    if (notify_thread != nullptr)
      {
        return;
      }

    {
      rtos::scheduler::critical_section cs;
      if (notify_semaphore == nullptr)
        {
          notify_semaphore
              = new (static_cast<void*> (notify_semaphore_storage))
                  rtos::semaphore_binary (0);
        }
    }

    rtos::thread::attributes attr;
    attr.th_priority = rtos::thread::priority::high;
    rtos::thread* th = new rtos::thread_allocated<> ("posix-timers", notifier,
                                                     nullptr, attr);
    {
      rtos::scheduler::critical_section cs;
      if (notify_thread == nullptr)
        {
          notify_thread = th;
          th = nullptr;
        }
    }
    // Two threads started it at the same time; unlikely, and harmless.
    (void)th;
  }

  /**
   * @brief Find a record.
   * @param [in] id The identifier of the timer.
   * @return The record, or `nullptr`.
   *
   * @details
   * The caller must hold the scheduler lock.
   */
  record*
  find (__posix_timer_t id)
  {
    for (record* r = timers; r != nullptr; r = r->next)
      {
        if (reinterpret_cast<__posix_timer_t> (r) == id)
          {
            return r;
          }
      }
    return nullptr;
  }

  /**
   * @brief Convert a time of a timer to ticks.
   * @param [in] ts Pointer to the time.
   * @param [out] ticks Pointer to the result.
   * @return Zero, or `EINVAL`.
   */
  int
  to_ticks (const timespec* ts, uint64_t* ticks)
  {
    if (ts->tv_sec < 0)
      {
        return EINVAL;
      }

    return __posix_timespec_to_ticks (ts, ticks);
  }

  /**
   * @brief Set `errno`, and return `-1`.
   * @param [in] error The error number.
   * @return Always `-1`.
   */
  int
  fail (int error)
  {
    errno = error;
    return -1;
  }

  /**
   * @brief Sleep for a number of ticks, at least.
   * @param [in] ticks The number of ticks.
   * @param [out] rmtp Pointer to the remaining time, or `nullptr`.
   * @return Zero, or `EINTR`.
   *
   * @details
   * The core sleeps up to one tick less than requested, so one is added.
   */
  int
  sleep_ticks (uint64_t ticks, timespec* rmtp)
  {
    const uint64_t max_duration
        = std::numeric_limits<rtos::clock::duration_t>::max ();
    const uint64_t start = rtos::sysclock.now ();
    const uint64_t duration = ticks >= max_duration ? max_duration : ticks + 1;

    rtos::result_t res = rtos::sysclock.sleep_for (
        static_cast<rtos::clock::duration_t> (duration));
    if (res == EINTR)
      {
        if (rmtp != nullptr)
          {
            const uint64_t now = rtos::sysclock.now ();
            const uint64_t end = start + ticks;
            __posix_ticks_to_timespec (end > now ? end - now : 0, rmtp);
          }
        return EINTR;
      }

    return 0;
  }
} // namespace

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
  static int
  nanosleep_impl (const timespec* rqtp, timespec* rmtp)
  {
    uint64_t ticks;
    if (rqtp == nullptr || to_ticks (rqtp, &ticks) != 0)
      {
        return fail (EINVAL);
      }

    if (ticks == 0)
      {
        return 0;
      }

    int res = sleep_ticks (ticks, rmtp);
    return res == 0 ? 0 : fail (res);
  }

  static int
  clock_nanosleep_impl (clockid_t clock_id, int flags, const timespec* rqtp,
                        timespec* rmtp)
  {
    if (clock_id != __posix_to_clockid (__POSIX_CLOCK_REALTIME)
        && clock_id != __posix_to_clockid (__POSIX_CLOCK_MONOTONIC))
      {
        return EINVAL;
      }

    if (rqtp == nullptr || (flags != 0 && flags != TIMER_ABSTIME))
      {
        return EINVAL;
      }

    if (flags == 0)
      {
        uint64_t ticks;
        if (to_ticks (rqtp, &ticks) != 0)
          {
            return EINVAL;
          }

        return ticks == 0 ? 0 : sleep_ticks (ticks, rmtp);
      }

    uint64_t timestamp;
    int res = __posix_timespec_to_timestamp (clock_id, rqtp, &timestamp);
    if (res != 0)
      {
        return res;
      }

    return rtos::sysclock.sleep_until (
               static_cast<rtos::clock::timestamp_t> (timestamp))
                   == EINTR
               ? EINTR
               : 0;
  }

  /**
   * @brief Suspend the calling thread for an interval.
   * @param [in] rqtp Pointer to the interval.
   * @param [out] rmtp Pointer to the remaining time, or `nullptr`.
   * @retval 0 The interval elapsed.
   * @retval -1 `errno` is `EINVAL` if the interval is not valid, or `EINTR`.
   *
   * @details
   * A cancellation point. The sleep lasts at least the interval, since one
   * tick is added to the sleep of the core.
   */
  int
  __posix_nanosleep (const timespec* rqtp, timespec* rmtp)
  {
    posix_layer::cancellation_enter ();
    int res = nanosleep_impl (rqtp, rmtp);
    posix_layer::cancellation_leave (res == -1 && errno == EINTR);
    return res;
  }

  /**
   * @brief Suspend the calling thread, on a given clock.
   * @param [in] clock_id The clock, `CLOCK_REALTIME` or `CLOCK_MONOTONIC`.
   * @param [in] flags Zero for an interval, `TIMER_ABSTIME` for a deadline.
   * @param [in] rqtp Pointer to the interval or to the deadline.
   * @param [out] rmtp Pointer to the remaining time, or `nullptr`.
   * @return Zero, or the error number: `EINVAL`, or `EINTR`.
   *
   * @details
   * A cancellation point. Unlike `nanosleep()`, it does not set `errno`.
   */
  int
  __posix_clock_nanosleep (clockid_t clock_id, int flags, const timespec* rqtp,
                           timespec* rmtp)
  {
    posix_layer::cancellation_enter ();
    int res = clock_nanosleep_impl (clock_id, flags, rqtp, rmtp);
    posix_layer::cancellation_leave (res == EINTR);
    return res;
  }

  int
  __posix_timer_create (clockid_t clock_id, struct sigevent* evp,
                        __posix_timer_t* timerid)
  {
    if (timerid == nullptr
        || (clock_id != __posix_to_clockid (__POSIX_CLOCK_REALTIME)
            && clock_id != __posix_to_clockid (__POSIX_CLOCK_MONOTONIC)))
      {
        return fail (EINVAL);
      }

    void (*function) (sigval) = nullptr;
    sigval value;
    value.sival_ptr = nullptr;
    if (evp != nullptr)
      {
        if (evp->sigev_notify == SIGEV_THREAD)
          {
            if (evp->sigev_notify_function == nullptr)
              {
                return fail (EINVAL);
              }
            function = evp->sigev_notify_function;
            value = evp->sigev_value;
          }
        else if (evp->sigev_notify != SIGEV_NONE)
          {
            return fail (EINVAL);
          }
      }

    if (function != nullptr)
      {
        start_notifier ();
      }

    record* r = new (std::nothrow)
        record{ nullptr, nullptr, function,
                value,   0,       0,
                0,       0,       static_cast<int> (clock_id),
                false,   false };
    if (r == nullptr)
      {
        return fail (EAGAIN);
      }

    r->object = new rtos::timer ("posix", expired, r,
                                 rtos::timer::periodic_initializer);
    {
      rtos::scheduler::critical_section cs;
      r->next = timers;
      timers = r;
    }

    *timerid = reinterpret_cast<__posix_timer_t> (r);
    return 0;
  }

  int
  __posix_timer_delete (__posix_timer_t timerid)
  {
    record* r;
    {
      rtos::scheduler::critical_section cs;
      r = find (timerid);
      if (r == nullptr)
        {
          return fail (EINVAL);
        }

      for (record** pp = &timers; *pp != nullptr; pp = &(*pp)->next)
        {
          if (*pp == r)
            {
              *pp = r->next;
              break;
            }
        }
    }

    r->object->stop ();
    // Let a notification in progress end, unless it is the one that
    // deletes the timer.
    while (r->in_callback && &rtos::this_thread::thread () != notify_thread)
      {
        rtos::this_thread::yield ();
      }

    delete r->object;
    delete r;
    return 0;
  }

  int
  __posix_timer_settime (__posix_timer_t timerid, int flags,
                         const struct itimerspec* value,
                         struct itimerspec* ovalue)
  {
    if (value == nullptr || (flags != 0 && flags != TIMER_ABSTIME))
      {
        return fail (EINVAL);
      }

    uint64_t first = 0;
    uint64_t interval = 0;
    bool disarm = value->it_value.tv_sec == 0 && value->it_value.tv_nsec == 0;
    if (to_ticks (&value->it_interval, &interval) != 0)
      {
        return fail (EINVAL);
      }

    record* r;
    {
      rtos::scheduler::critical_section cs;
      r = find (timerid);
    }
    if (r == nullptr)
      {
        return fail (EINVAL);
      }

    if (!disarm)
      {
        if (flags == 0)
          {
            if (to_ticks (&value->it_value, &first) != 0)
              {
                return fail (EINVAL);
              }
          }
        else
          {
            uint64_t timestamp;
            if (__posix_timespec_to_timestamp (
                    __posix_to_clockid (r->clock_id), &value->it_value,
                    &timestamp)
                != 0)
              {
                return fail (EINVAL);
              }
            const uint64_t now = rtos::sysclock.now ();
            first = timestamp > now ? timestamp - now : 0;
          }
      }

    if (ovalue != nullptr)
      {
        __posix_timer_gettime (timerid, ovalue);
      }

    r->object->stop ();
    if (disarm)
      {
        rtos::interrupts::critical_section ics;
        r->armed = false;
        return 0;
      }

    if (first == 0)
      {
        // As the core, an expiration at once is the next tick.
        first = 1;
      }

    const uint64_t max_duration
        = std::numeric_limits<rtos::clock::duration_t>::max ();
    if (first > max_duration)
      {
        first = max_duration;
      }
    if (interval > max_duration)
      {
        interval = max_duration;
      }

    {
      rtos::interrupts::critical_section ics;
      r->deadline = rtos::sysclock.now () + first;
      r->interval = interval;
      r->armed = true;
    }

    r->object->start (static_cast<rtos::clock::duration_t> (first),
                      static_cast<rtos::clock::duration_t> (interval));
    return 0;
  }

  int
  __posix_timer_gettime (__posix_timer_t timerid, struct itimerspec* value)
  {
    if (value == nullptr)
      {
        return fail (EINVAL);
      }

    rtos::scheduler::critical_section cs;
    record* r = find (timerid);
    if (r == nullptr)
      {
        return fail (EINVAL);
      }

    uint64_t remaining = 0;
    uint64_t interval;
    {
      rtos::interrupts::critical_section ics;
      interval = r->interval;
      if (r->armed)
        {
          const uint64_t now = rtos::sysclock.now ();
          remaining = r->deadline > now ? r->deadline - now : 0;
        }
    }

    __posix_ticks_to_timespec (remaining, &value->it_value);
    __posix_ticks_to_timespec (interval, &value->it_interval);
    return 0;
  }

  int
  __posix_timer_getoverrun (__posix_timer_t timerid)
  {
    rtos::scheduler::critical_section cs;
    record* r = find (timerid);
    if (r == nullptr)
      {
        return fail (EINVAL);
      }

    return static_cast<int> (r->overrun);
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/timer-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
