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
#include <cmsis-plus/posix-layer/pthread.h>
#include <cmsis-plus/rtos/os.h>

#include <cerrno>
#include <cstdint>
#include <new>

// ----------------------------------------------------------------------------

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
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
   * @brief The record of a thread known to the layer.
   *
   * @details
   * The identifier of a thread, `pthread_t`, is the address of its
   * record. The records of the threads created by the layer own the
   * thread object, and are released by `pthread_join()`, or, for the
   * detached threads, by the first function of the layer that runs after
   * the thread terminated. The record of a thread that was not created
   * by the layer, such as the main thread, is created by the first call
   * of `pthread_self()` in that thread, and is never released.
   */
  struct record
  {
    /** @brief The next record of the list. */
    record* next;
    /** @brief The core thread; set by the thread, when it starts. */
    rtos::thread* thread;
    /** @brief The thread object owned by the layer, or `nullptr`. */
    rtos::thread* object;
    /** @brief The start routine of the application. */
    void* (*start) (void*);
    /** @brief The argument of the start routine. */
    void* arg;
    /** @brief True if the thread was detached. */
    bool detached;
    /** @brief The thread-specific data, owned by `pthread-key.cpp`. */
    void* tsd;
  };

  /**
   * @brief The list of the records; protected by the scheduler lock.
   */
  record* records = nullptr;

  /**
   * @brief The value of the concurrency level, which has no effect.
   */
  int concurrency_level = 0;

  /**
   * @brief The storage of the mutex used by `pthread_once()`.
   */
  alignas (rtos::mutex) unsigned char once_mutex_storage[sizeof (rtos::mutex)];

  /**
   * @brief The mutex used by `pthread_once()`, or `nullptr` before the
   *  first use.
   */
  rtos::mutex* once_mutex = nullptr;

  /**
   * @brief The core thread of a record.
   * @param [in] r Pointer to the record.
   * @return The thread, or `nullptr` if it was not created yet.
   */
  rtos::thread*
  core_thread (const record* r)
  {
    return r->object != nullptr ? r->object : r->thread;
  }

  /**
   * @brief Find the record of a thread identifier.
   * @param [in] id The thread identifier.
   * @return The record, or `nullptr` if the thread is not known.
   *
   * @details
   * The caller must hold the scheduler lock.
   */
  record*
  find (__posix_pthread_t id)
  {
    for (record* r = records; r != nullptr; r = r->next)
      {
        if (reinterpret_cast<__posix_pthread_t> (r) == id)
          {
            return r;
          }
      }
    return nullptr;
  }

  /**
   * @brief Remove a record from the list.
   * @param [in] r Pointer to the record.
   *
   * @details
   * The caller must hold the scheduler lock.
   */
  void
  unlink (record* r)
  {
    for (record** pp = &records; *pp != nullptr; pp = &(*pp)->next)
      {
        if (*pp == r)
          {
            *pp = r->next;
            return;
          }
      }
  }

  /**
   * @brief Release the records of the detached threads which terminated.
   *
   * @details
   * Called by the functions that create, join, or detach threads, so
   * the resources of a detached thread are released late, but without a
   * reaper thread.
   */
  void
  reap (void)
  {
    for (;;)
      {
        record* found = nullptr;
        {
          rtos::scheduler::critical_section cs;
          for (record* r = records; r != nullptr; r = r->next)
            {
              if (r->detached && r->object != nullptr
                  && r->object->state () == rtos::thread::state::destroyed)
                {
                  found = r;
                  break;
                }
            }
          if (found != nullptr)
            {
              unlink (found);
            }
        }

        if (found == nullptr)
          {
            return;
          }

        delete found->object;
        delete found;
      }
  }

  /**
   * @brief The function of the core threads created by the layer.
   * @param [in] args Pointer to the record.
   * @return The value returned by the start routine of the application.
   */
  void*
  entry (void* args)
  {
    record* r = static_cast<record*> (args);
    r->thread = &rtos::this_thread::thread ();
    void* value = r->start (r->arg);
    os::posix_layer::run_key_destructors ();
    return value;
  }
} // namespace

namespace os::posix_layer
{
  void**
  thread_data_slot (void)
  {
    record* r = reinterpret_cast<record*> (__posix_pthread_self ());
    return r != nullptr ? &r->tsd : nullptr;
  }
} // namespace os::posix_layer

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
   * @brief Create a thread.
   * @param [out] thread Pointer to the identifier of the new thread.
   * @param [in] attr Pointer to the attributes, or `nullptr` for the
   *  defaults.
   * @param [in] start_routine The function of the thread.
   * @param [in] arg The argument of the function.
   * @retval 0 The thread was created.
   * @retval EINVAL A pointer is null.
   * @retval EAGAIN There was no memory for the thread.
   *
   * @details
   * The identifier is written before the thread starts. A thread with
   * a higher priority than the creator runs before the function
   * returns. Unless the attributes give a stack, the stack is allocated
   * by the system, and released with the thread. Detached threads are
   * released late (see `pthread_detach()`).
   */
  int
  __posix_pthread_create (__posix_pthread_t* thread,
                          const __posix_pthread_attr_t* attr,
                          void* (*start_routine) (void*), void* arg)
  {
    if (thread == nullptr || start_routine == nullptr)
      {
        return EINVAL;
      }

    reap ();

    rtos::thread::attributes ta;
    bool detached = false;
    if (attr != nullptr)
      {
        detached = attr->detachstate == __POSIX_PTHREAD_CREATE_DETACHED;
        ta.th_stack_size_bytes = static_cast<std::size_t> (attr->stacksize);
        ta.th_stack_address = attr->stackaddr;
      }

    if (attr != nullptr
        && attr->inheritsched == __POSIX_PTHREAD_EXPLICIT_SCHED)
      {
        ta.th_priority
            = static_cast<rtos::thread::priority_t> (attr->priority);
      }
    else
      {
        ta.th_priority = rtos::this_thread::thread ().priority_assigned ();
      }

    record* r
        = new (std::nothrow) record{ nullptr, nullptr,  nullptr, start_routine,
                                     arg,     detached, nullptr };
    if (r == nullptr)
      {
        return EAGAIN;
      }

    {
      rtos::scheduler::critical_section cs;
      r->next = records;
      records = r;
    }

    // The thread may use the identifier at once.
    *thread = reinterpret_cast<__posix_pthread_t> (r);

    rtos::thread* object;
    if (ta.th_stack_address != nullptr)
      {
        object = new rtos::thread ("posix", entry, r, ta);
      }
    else
      {
        object = new rtos::thread_allocated<> ("posix", entry, r, ta);
      }

    if (object == nullptr)
      {
        {
          rtos::scheduler::critical_section cs;
          unlink (r);
        }
        delete r;
        return EAGAIN;
      }

    r->object = object;
    if (detached)
      {
        // It cannot fail for a thread that was just created.
        object->detach ();
      }

    return 0;
  }

  /**
   * @brief Detach a thread.
   * @param [in] thread The identifier of the thread.
   * @retval 0 The thread was detached.
   * @retval ESRCH The thread is not known.
   * @retval EINVAL The thread is already detached.
   *
   * @details
   * The resources of a detached thread are released by the first call of
   * `pthread_create()`, `pthread_join()`, or `pthread_detach()` that
   * follows the termination of the thread.
   */
  int
  __posix_pthread_detach (__posix_pthread_t thread)
  {
    rtos::thread* th;
    {
      rtos::scheduler::critical_section cs;
      record* r = find (thread);
      if (r == nullptr || core_thread (r) == nullptr)
        {
          return ESRCH;
        }
      if (r->detached)
        {
          return EINVAL;
        }
      r->detached = true;
      th = core_thread (r);
    }

    rtos::result_t res = th->detach ();
    // A thread which already terminated cannot be detached in the core,
    // but its record is released as for any detached thread.
    if (res != rtos::result::ok
        && th->state () != rtos::thread::state::destroyed)
      {
        return static_cast<int> (res);
      }

    reap ();
    return 0;
  }

  /**
   * @brief Compare two thread identifiers.
   * @param [in] thread1 The first identifier.
   * @param [in] thread2 The second identifier.
   * @return A non-zero value if the identifiers are equal, otherwise
   *  zero.
   */
  int
  __posix_pthread_equal (__posix_pthread_t thread1, __posix_pthread_t thread2)
  {
    return thread1 == thread2 ? 1 : 0;
  }

  /**
   * @brief Terminate the calling thread.
   * @param [in] value_ptr The value for `pthread_join()`.
   *
   * @details
   * The cleanup handlers and the thread-specific data destructors are
   * not supported yet. Cannot be invoked from interrupt handlers.
   */
  void
  __posix_pthread_exit (void* value_ptr)
  {
    os::posix_layer::run_key_destructors ();
    rtos::this_thread::exit (value_ptr);
  }

  /**
   * @brief Wait for the termination of a thread.
   * @param [in] thread The identifier of the thread.
   * @param [out] value_ptr Pointer to the value returned by the thread,
   *  or `nullptr`.
   * @retval 0 The thread terminated.
   * @retval ESRCH The thread is not known.
   * @retval EINVAL The thread is detached.
   * @retval EDEADLK The thread is the calling thread.
   *
   * @details
   * The resources of the thread are released. A thread must be joined
   * only once. Cannot be invoked from interrupt handlers.
   */
  int
  __posix_pthread_join (__posix_pthread_t thread, void** value_ptr)
  {
    reap ();

    record* r;
    rtos::thread* th;
    {
      rtos::scheduler::critical_section cs;
      r = find (thread);
      if (r == nullptr || core_thread (r) == nullptr)
        {
          return ESRCH;
        }
      if (r->detached)
        {
          return EINVAL;
        }
      th = core_thread (r);
    }

    if (th == &rtos::this_thread::thread ())
      {
        return EDEADLK;
      }

    void* value = nullptr;
    rtos::result_t res = th->join (&value);
    if (res != rtos::result::ok)
      {
        return static_cast<int> (res);
      }

    if (value_ptr != nullptr)
      {
        *value_ptr = value;
      }

    if (r->object != nullptr)
      {
        {
          rtos::scheduler::critical_section cs;
          unlink (r);
        }
        delete r->object;
        delete r;
      }

    return 0;
  }

  /**
   * @brief Get the identifier of the calling thread.
   * @return The identifier, or zero if there is no memory for the
   *  record of a thread which was not created by the layer.
   *
   * @details
   * The record of such a thread, for example the main thread, is created
   * at the first call, and is never released.
   */
  __posix_pthread_t
  __posix_pthread_self (void)
  {
    rtos::thread* me = &rtos::this_thread::thread ();
    {
      rtos::scheduler::critical_section cs;
      for (record* r = records; r != nullptr; r = r->next)
        {
          if (core_thread (r) == me)
            {
              return reinterpret_cast<__posix_pthread_t> (r);
            }
        }
    }

    record* r = new (std::nothrow)
        record{ nullptr, me, nullptr, nullptr, nullptr, false, nullptr };
    if (r == nullptr)
      {
        return 0;
      }

    rtos::scheduler::critical_section cs;
    r->next = records;
    records = r;
    return reinterpret_cast<__posix_pthread_t> (r);
  }

  /**
   * @brief Get the scheduling parameters of a thread.
   * @param [in] thread The identifier of the thread.
   * @param [out] policy Pointer to the policy.
   * @param [out] param Pointer to the parameters.
   * @retval 0 The values were returned.
   * @retval EINVAL A pointer is null.
   * @retval ESRCH The thread is not known.
   *
   * @details
   * The policy is always `SCHED_RR`, and the priority is the assigned
   * one, without the effect of the priority inheritance.
   */
  int
  __posix_pthread_getschedparam (__posix_pthread_t thread, int* policy,
                                 struct sched_param* param)
  {
    if (policy == nullptr || param == nullptr)
      {
        return EINVAL;
      }

    rtos::scheduler::critical_section cs;
    record* r = find (thread);
    if (r == nullptr || core_thread (r) == nullptr)
      {
        return ESRCH;
      }

    *policy = __POSIX_SCHED_RR;
    param->sched_priority
        = static_cast<int> (core_thread (r)->priority_assigned ());
    return 0;
  }

  /**
   * @brief Set the scheduling parameters of a thread.
   * @param [in] thread The identifier of the thread.
   * @param [in] policy The policy.
   * @param [in] param Pointer to the parameters.
   * @retval 0 The parameters were set.
   * @retval EINVAL A pointer is null, the policy is not supported, or the
   *  priority is outside the range of the thread priorities.
   * @retval ESRCH The thread is not known.
   *
   * @details
   * `SCHED_FIFO` is accepted, and runs as `SCHED_RR`.
   */
  int
  __posix_pthread_setschedparam (__posix_pthread_t thread, int policy,
                                 const struct sched_param* param)
  {
    if (param == nullptr
        || (policy != __POSIX_SCHED_FIFO && policy != __POSIX_SCHED_RR))
      {
        return EINVAL;
      }

    return __posix_pthread_setschedprio (thread, param->sched_priority);
  }

  /**
   * @brief Set the scheduling priority of a thread.
   * @param [in] thread The identifier of the thread.
   * @param [in] prio The new priority.
   * @retval 0 The priority was set.
   * @retval EINVAL The priority is outside the range of the thread
   *  priorities.
   * @retval ESRCH The thread is not known.
   */
  int
  __posix_pthread_setschedprio (__posix_pthread_t thread, int prio)
  {
    if (prio < __POSIX_SCHED_PRIORITY_MIN || prio > __POSIX_SCHED_PRIORITY_MAX)
      {
        return EINVAL;
      }

    rtos::thread* th;
    {
      rtos::scheduler::critical_section cs;
      record* r = find (thread);
      if (r == nullptr || core_thread (r) == nullptr)
        {
          return ESRCH;
        }
      th = core_thread (r);
    }

    return static_cast<int> (
        th->priority (static_cast<rtos::thread::priority_t> (prio)));
  }

  /**
   * @brief Get the concurrency level.
   * @return The value set by `pthread_setconcurrency()`, initially zero.
   *
   * @details
   * The value has no effect.
   */
  int
  __posix_pthread_getconcurrency (void)
  {
    return concurrency_level;
  }

  /**
   * @brief Set the concurrency level.
   * @param [in] new_level The new level.
   * @retval 0 The level was stored.
   * @retval EINVAL The level is negative.
   *
   * @details
   * The value is only stored; the scheduler does not use it.
   */
  int
  __posix_pthread_setconcurrency (int new_level)
  {
    if (new_level < 0)
      {
        return EINVAL;
      }

    concurrency_level = new_level;
    return 0;
  }

  /**
   * @brief Run an initialisation routine once.
   * @param [in,out] once_control Pointer to the control, initialised
   *  with `PTHREAD_ONCE_INIT`.
   * @param [in] init_routine The routine.
   * @retval 0 The routine was run, by this call or by an earlier one.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * The threads which call the function while the routine runs, wait
   * for it to complete. A routine that calls `pthread_once()` for the
   * same control returns immediately. Cannot be invoked from interrupt
   * handlers.
   */
  int
  __posix_pthread_once (__posix_pthread_once_t* once_control,
                        void (*init_routine) (void))
  {
    if (once_control == nullptr || init_routine == nullptr)
      {
        return EINVAL;
      }

    if (once_control->state == 2)
      {
        return 0;
      }

    if (once_mutex == nullptr)
      {
        rtos::scheduler::critical_section cs;
        if (once_mutex == nullptr)
          {
            rtos::mutex::attributes attr;
            attr.mx_type = rtos::mutex::type::recursive;
            attr.mx_protocol = rtos::mutex::protocol::none;
            attr.mx_interruptible = false;
            once_mutex = new (static_cast<void*> (once_mutex_storage))
                rtos::mutex (attr);
          }
      }

    once_mutex->lock ();
    if (once_control->state == 0)
      {
        once_control->state = 1;
        init_routine ();
        once_control->state = 2;
      }
    once_mutex->unlock ();
    return 0;
  }

  /**
   * @brief Register the handlers of `fork()`.
   * @param [in] prepare Ignored.
   * @param [in] parent Ignored.
   * @param [in] child Ignored.
   * @retval 0 Always.
   *
   * @details
   * There is no `fork()`, so the handlers are never called, and are not
   * stored.
   */
  int
  __posix_pthread_atfork (void (*prepare) (void), void (*parent) (void),
                          void (*child) (void))
  {
    (void)prepare;
    (void)parent;
    (void)child;
    return 0;
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/pthread-thread-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
