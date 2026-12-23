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
     * @details
     * If the cancellation of the calling thread is pending and enabled, and
     * the wait was interrupted, the thread terminates here, and the
     * function does not return. A wait that completed normally does not
     * act on the request, which stays pending for the next point.
     */
    void
    cancellation_leave (bool interrupted);
  } // namespace posix_layer
} // namespace os

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_INTERNAL_H_ */

// ----------------------------------------------------------------------------
