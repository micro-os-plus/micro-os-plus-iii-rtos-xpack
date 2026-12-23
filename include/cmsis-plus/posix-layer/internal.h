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

#ifndef CMSIS_PLUS_POSIX_LAYER_INTERNAL_H_
#define CMSIS_PLUS_POSIX_LAYER_INTERNAL_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

#include <cmsis-plus/posix-layer/types.h>
#include <cmsis-plus/rtos/os.h>

/**
 * @file
 * @brief Internal declarations shared by the sources of the POSIX layer.
 *
 * @details
 * The declarations are C++ only, and are not part of the interface of the
 * layer.
 */

// ----------------------------------------------------------------------------

#if defined(__GNUC__) // Both GCC and Clang, since Clang defines it too.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpadded"
#endif // defined(__GNUC__)

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
#pragma clang diagnostic ignored "-Wpre-c++14-compat"
#endif // defined(__clang__)

// ----------------------------------------------------------------------------

namespace os
{
  namespace posix_layer
  {
    /**
     * @brief Get the mutex object of a layer mutex, constructing it if
     *  needed.
     * @param [in,out] m Pointer to the layer mutex.
     * @return A pointer to the mutex object, or `nullptr` if the mutex
     *  was destroyed.
     *
     * @details
     * A mutex initialised with the static initialiser is constructed
     * by the first function that uses it.
     */
    rtos::mutex*
    get_mutex (__posix_pthread_mutex_t* m);

    /**
     * @brief Get the slot of the thread-specific data of the calling
     *  thread.
     * @return A pointer to the slot, or `nullptr` if the record of the
     *  thread could not be allocated.
     *
     * @details
     * The slot is owned by `pthread-key.cpp`, which stores there a
     * pointer to its table of values; it is `nullptr` until the thread
     * uses a key.
     */
    void**
    thread_data_slot (void);

    /**
     * @brief Call the destructors of the thread-specific data of the
     *  calling thread, and release its table.
     *
     * @details
     * Called when the thread terminates, after the start routine returns
     * or from `pthread_exit()`.
     */
    void
    run_key_destructors (void);

    /**
     * @brief Enter a cancellation point.
     *
     * @details
     * Called by the functions of the layer that may block, before the call
     * of the core. If the cancellation of the calling thread is pending, and
     * enabled, the thread terminates here, and the function does not return;
     * otherwise a request that arrives while the thread waits ends the wait.
     */
    void
    cancellation_enter (void);

    /**
     * @brief Leave a cancellation point.
     * @param [in] interrupted `true` if the wait ended, or may have ended,
     *  because of an interruption.
     *
     * @param [in] signalled The condition variable of the wait, which is
     *  signalled once more if the thread terminates here, or `nullptr`.
     *
     * @details
     * If the cancellation of the calling thread is pending and enabled, and
     * the wait was interrupted, the thread terminates here, and the
     * function does not return. A wait that completed normally does not
     * act on the request, which stays pending for the next point; the
     * interrupted flag set by `pthread_cancel()` is cleared, so it does not
     * end the next waits.
     *
     * A cancelled thread must not consume a signal of a condition variable,
     * hence the parameter, used by the waits for condition variables.
     */
    void
    cancellation_leave (bool interrupted,
                        rtos::condition_variable* signalled = nullptr);

    /**
     * @brief Restore the default cancellation state of the calling thread.
     *
     * @details
     * Enables the cancellation, discards a pending request, and leaves all
     * cancellation points. Used by the threads of the layer which run a
     * sequence of functions of the application, each of them as if it were a
     * new thread.
     */
    void
    cancellation_reset (void);

    /**
     * @brief The attributes of the internal mutexes of the layer.
     *
     * @details
     * The default attributes, but the lock operations do not end with
     * `EINTR`, since the functions of the layer which use these mutexes
     * cannot report it.
     */
    struct uninterruptible_mutex_attributes : public rtos::mutex::attributes
    {
      /**
       * @brief Construct the attributes.
       *
       * @details
       * Clears `mx_interruptible`.
       */
      constexpr uninterruptible_mutex_attributes ();
    };

    /**
     * @brief Keep the interrupted flag of the calling thread away from the
     *  internal waits of the layer.
     *
     * @details
     * The wait of a condition variable returns at once, with the mutex
     * still locked, while the flag is set, so a loop which waits for a
     * predicate would never release the mutex. The flag is cleared before
     * each wait, with `defer()`, and set again by the destructor.
     */
    class interruption_deferrer
    {
    public:
      /**
       * @brief Construct the object, with nothing deferred.
       */
      interruption_deferrer () = default;

      /**
       * @brief Set the flag again, if it was cleared.
       *
       * @details
       * The interruption is delivered to the next wait of the application.
       */
      ~interruption_deferrer ();

      /**
       * @cond ignore
       */

      // The rule of five.
      interruption_deferrer (const interruption_deferrer&) = delete;
      interruption_deferrer (interruption_deferrer&&) = delete;
      interruption_deferrer&
      operator= (const interruption_deferrer&)
          = delete;
      interruption_deferrer&
      operator= (interruption_deferrer&&)
          = delete;

      /**
       * @endcond
       */

      /**
       * @brief Clear the flag, and remember it, if it is set.
       *
       * @details
       * Must be called before each wait of a loop.
       */
      void
      defer (void);

    private:
      /** @brief True if the flag was cleared by `defer()`. */
      bool deferred_ = false;
    };
  } // namespace posix_layer
} // namespace os

// ============================================================================
// Inline & template implementations.

namespace os
{
  namespace posix_layer
  {
    constexpr uninterruptible_mutex_attributes::
        uninterruptible_mutex_attributes ()
    {
      mx_interruptible = false;
    }

    inline interruption_deferrer::~interruption_deferrer ()
    {
      if (deferred_)
        {
          rtos::this_thread::thread ().interrupt (true);
        }
    }

    inline void
    interruption_deferrer::defer (void)
    {
      rtos::thread& th = rtos::this_thread::thread ();
      if (th.interrupted ())
        {
          th.interrupt (false);
          deferred_ = true;
        }
    }
  } // namespace posix_layer
} // namespace os

#if defined(__GNUC__) // Both GCC and Clang, since Clang defines it too.
#pragma GCC diagnostic pop
#endif // defined(__GNUC__)

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_INTERNAL_H_ */

// ----------------------------------------------------------------------------
