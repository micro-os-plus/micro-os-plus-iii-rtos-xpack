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
