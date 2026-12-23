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

#ifndef CMSIS_PLUS_POSIX_LAYER_TYPES_H_
#define CMSIS_PLUS_POSIX_LAYER_TYPES_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief Types and constants of the POSIX layer.
 *
 * @details
 * The types and the constants of the layer have prefixed names, since the
 * C library of a host defines the standard ones, with other sizes and
 * values. The standard names are defined by the headers in
 * `cmsis-plus/posix/` (for the cross builds), or by
 * `cmsis-plus/posix-layer/redefinitions.h` (for the tests on a host).
 *
 * The mutex type has opaque storage for an `os::rtos::mutex`, whose size
 * is checked by the sources of the layer. The header cannot include the
 * C API declarations, since the standard names are defined by
 * `<sys/types.h>`, which they include themselves.
 */

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wreserved-macro-identifier"
#pragma clang diagnostic ignored "-Wpadded"
#elif defined(__GNUC__) // GCC only, since Clang is handled above.
#pragma GCC diagnostic ignored "-Wpadded"
#endif // defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  /**
   * @brief The state of a mutex of the layer.
   *
   * @details
   * A mutex initialised statically, with `PTHREAD_MUTEX_INITIALIZER`, has
   * the state zero, and is constructed by the first function that uses
   * it.
   */
  enum
  {
    /** @brief Not constructed; the value of a static initialiser. */
    __POSIX_PTHREAD_MUTEX_STATE_STATIC = 0,
    /** @brief Constructed, ready to use. */
    __POSIX_PTHREAD_MUTEX_STATE_READY = 1,
    /** @brief Destroyed; the functions return `EINVAL`. */
    __POSIX_PTHREAD_MUTEX_STATE_DESTROYED = 2
  };

  /**
   * @brief The number of pointer-sized words of the storage of a mutex.
   *
   * @details
   * It must be large enough for an `os::rtos::mutex`, which is checked at
   * compile time by the sources of the layer; an application can define
   * it, if the default is too small.
   */
#if !defined(OS_INTEGER_POSIX_LAYER_MUTEX_STORAGE_WORDS)
#define OS_INTEGER_POSIX_LAYER_MUTEX_STORAGE_WORDS (16)
#endif

  /**
   * @brief The type of a mutex of the layer.
   *
   * @details
   * The `storage` member holds an `os::rtos::mutex`, constructed by
   * `pthread_mutex_init()`, or at the first use of a mutex initialised
   * statically. The members must be treated as opaque.
   */
  typedef struct
  {
    /** @cond ignore */
    void* storage[OS_INTEGER_POSIX_LAYER_MUTEX_STORAGE_WORDS];
    int state;
    /** @endcond */
  } __posix_pthread_mutex_t;

  /**
   * @brief The type of the attributes of a mutex of the layer.
   *
   * @details
   * The members must be treated as opaque.
   */
  typedef struct
  {
    /** @cond ignore */
    int type;
    int protocol;
    int robust;
    int prioceiling;
    /** @endcond */
  } __posix_pthread_mutexattr_t;

  /**
   * @brief The static initialiser of a mutex of the layer.
   */
#define __POSIX_PTHREAD_MUTEX_INITIALIZER \
  { {}, __POSIX_PTHREAD_MUTEX_STATE_STATIC }

  /**
   * @name Mutex types
   * @{
   */

  /** @brief A mutex without checks, which deadlocks if locked twice. */
#define __POSIX_PTHREAD_MUTEX_NORMAL 0
  /** @brief A mutex which returns errors for the misuse. */
#define __POSIX_PTHREAD_MUTEX_ERRORCHECK 1
  /** @brief A mutex which can be locked several times by its owner. */
#define __POSIX_PTHREAD_MUTEX_RECURSIVE 2
  /** @brief The type of a mutex with default attributes. */
#define __POSIX_PTHREAD_MUTEX_DEFAULT __POSIX_PTHREAD_MUTEX_NORMAL

  /**
   * @}
   */

  /**
   * @name Clocks
   *
   * @details
   * The values are those of newlib, so that the cross builds can use the
   * standard names directly; the sources check it.
   * @{
   */

  /** @brief The clock of the time of the day, which can be set. */
#define __POSIX_CLOCK_REALTIME 1
  /** @brief The clock which counts from the start, and cannot be set. */
#define __POSIX_CLOCK_MONOTONIC 4

  /**
   * @}
   */

  /**
   * @name Mutex robustness
   * @{
   */

  /** @brief The owner that terminates leaves the mutex locked. */
#define __POSIX_PTHREAD_MUTEX_STALLED 0
  /** @brief The death of the owner is reported to the next owner. */
#define __POSIX_PTHREAD_MUTEX_ROBUST 1

  /**
   * @}
   */

  /**
   * @name Priorities
   *
   * @details
   * The priorities of the layer are the priorities of the core, and the
   * range excludes the idle and the interrupt priorities; the sources
   * check the values.
   * @{
   */

  /** @brief The lowest priority of a thread. */
#define __POSIX_SCHED_PRIORITY_MIN 32
  /** @brief The highest priority of a thread. */
#define __POSIX_SCHED_PRIORITY_MAX 223

  /**
   * @}
   */

  /**
   * @name Mutex protocols
   * @{
   */

  /** @brief The priority of the owner is not changed. */
#define __POSIX_PTHREAD_PRIO_NONE 0
  /** @brief The owner inherits the priority of the waiting threads. */
#define __POSIX_PTHREAD_PRIO_INHERIT 1
  /** @brief The owner runs at the priority ceiling of the mutex. */
#define __POSIX_PTHREAD_PRIO_PROTECT 2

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

#endif /* CMSIS_PLUS_POSIX_LAYER_TYPES_H_ */

// ----------------------------------------------------------------------------
