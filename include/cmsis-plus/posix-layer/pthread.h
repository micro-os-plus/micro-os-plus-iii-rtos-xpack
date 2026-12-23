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

#ifndef CMSIS_PLUS_POSIX_LAYER_PTHREAD_H_
#define CMSIS_PLUS_POSIX_LAYER_PTHREAD_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

#include <cmsis-plus/posix-layer/types.h>

#include <sys/types.h>
#include <time.h>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief Declarations of the thread functions of the POSIX layer.
 *
 * @details
 * The functions have the names of the POSIX functions, prefixed with
 * `__posix_`; see `types.h` for the reasons. The documentation of a
 * function lists its differences from the standard.
 */

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wreserved-macro-identifier"
#elif defined(__GNUC__) // GCC only, since Clang is handled above.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#endif // defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  /**
   * @name Mutex attributes
   * @{
   */

  int
  __posix_pthread_mutexattr_init (__posix_pthread_mutexattr_t* attr);

  int
  __posix_pthread_mutexattr_destroy (__posix_pthread_mutexattr_t* attr);

  int
  __posix_pthread_mutexattr_gettype (const __posix_pthread_mutexattr_t* attr,
                                     int* type);

  int
  __posix_pthread_mutexattr_settype (__posix_pthread_mutexattr_t* attr,
                                     int type);

  int
  __posix_pthread_mutexattr_getprotocol (
      const __posix_pthread_mutexattr_t* attr, int* protocol);

  int
  __posix_pthread_mutexattr_setprotocol (__posix_pthread_mutexattr_t* attr,
                                         int protocol);

  /**
   * @}
   */

  /**
   * @name Mutexes
   * @{
   */

  int
  __posix_pthread_mutexattr_getrobust (const __posix_pthread_mutexattr_t* attr,
                                       int* robust);

  int
  __posix_pthread_mutexattr_setrobust (__posix_pthread_mutexattr_t* attr,
                                       int robust);

  int
  __posix_pthread_mutexattr_getprioceiling (
      const __posix_pthread_mutexattr_t* attr, int* prioceiling);

  int
  __posix_pthread_mutexattr_setprioceiling (__posix_pthread_mutexattr_t* attr,
                                            int prioceiling);

  int
  __posix_pthread_mutex_getprioceiling (const __posix_pthread_mutex_t* mutex,
                                        int* prioceiling);

  int
  __posix_pthread_mutex_setprioceiling (__posix_pthread_mutex_t* mutex,
                                        int prioceiling, int* old_ceiling);

  int
  __posix_pthread_mutex_consistent (__posix_pthread_mutex_t* mutex);

  int
  __posix_pthread_mutex_init (__posix_pthread_mutex_t* mutex,
                              const __posix_pthread_mutexattr_t* attr);

  int
  __posix_pthread_mutex_destroy (__posix_pthread_mutex_t* mutex);

  int
  __posix_pthread_mutex_lock (__posix_pthread_mutex_t* mutex);

  int
  __posix_pthread_mutex_trylock (__posix_pthread_mutex_t* mutex);

  int
  __posix_pthread_mutex_unlock (__posix_pthread_mutex_t* mutex);

  /**
   * @brief Lock a mutex, waiting until an absolute `CLOCK_REALTIME` time.
   * @param [in,out] mutex Pointer to the mutex.
   * @param [in] abstime Pointer to the deadline.
   * @retval 0 The mutex was locked.
   * @retval ETIMEDOUT The mutex could not be locked before the deadline.
   * @retval EINVAL A pointer is null, the mutex was destroyed, or the
   *  deadline is not valid and the mutex could not be locked at once.
   * @retval EDEADLK The mutex is error-checking, and is already owned by
   *  the calling thread.
   *
   * @details
   * Same as `__posix_pthread_mutex_clocklock()` with `CLOCK_REALTIME`.
   */
  int
  __posix_pthread_mutex_timedlock (__posix_pthread_mutex_t* mutex,
                                   const struct timespec* abstime);

  /**
   * @brief Lock a mutex, waiting until an absolute time of a clock.
   * @param [in,out] mutex Pointer to the mutex.
   * @param [in] clock_id The clock of the deadline, `CLOCK_REALTIME` or
   *  `CLOCK_MONOTONIC`.
   * @param [in] abstime Pointer to the deadline.
   * @retval 0 The mutex was locked.
   * @retval ETIMEDOUT The mutex could not be locked before the deadline.
   * @retval EINVAL A pointer is null, the mutex was destroyed, the clock
   *  is not supported, or the deadline is not valid and the mutex could
   *  not be locked at once.
   * @retval EDEADLK The mutex is error-checking, and is already owned by
   *  the calling thread.
   *
   * @details
   * The mutex is tried first, so the deadline is not checked when it can be
   * locked at once. Otherwise the deadline is converted to the time stamp
   * of `sysclock`, rounded up to a whole tick, and the function waits
   * until it, without returning `EINTR`.
   */
  int
  __posix_pthread_mutex_clocklock (__posix_pthread_mutex_t* mutex,
                                   clockid_t clock_id,
                                   const struct timespec* abstime);

  /**
   * @}
   */

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_PTHREAD_H_ */

// ----------------------------------------------------------------------------
