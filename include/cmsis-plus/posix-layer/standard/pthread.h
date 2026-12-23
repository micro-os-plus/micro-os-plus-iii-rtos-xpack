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

#ifndef CMSIS_PLUS_POSIX_LAYER_STANDARD_PTHREAD_H_
#define CMSIS_PLUS_POSIX_LAYER_STANDARD_PTHREAD_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

/**
 * @file
 * @brief The `<pthread.h>` header of the POSIX layer.
 *
 * @details
 * Newlib declares no `pthread_*` function, so, when the layer is enabled,
 * this header declares the supported ones under the standard names, which
 * are weak aliases of the prefixed functions of the layer. When the layer
 * is not enabled, it forwards to the header of the toolchain.
 */

#include <cmsis-plus/os-versions.h>

// On a host, the C library defines the standard names, and the tests use
// `posix-layer/redefinitions.h`, so the header of the host is used.
#if defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD)

// ----------------------------------------------------------------------------

#include <sys/_pthreadtypes.h>
#include <sys/types.h>
#include <time.h>

#include <cmsis-plus/posix-layer/types.h>

#ifndef _POSIX_THREAD_PRIO_INHERIT
#define _POSIX_THREAD_PRIO_INHERIT 200809L
#endif

#define PTHREAD_MUTEX_INITIALIZER __POSIX_PTHREAD_MUTEX_INITIALIZER

#define PTHREAD_MUTEX_NORMAL __POSIX_PTHREAD_MUTEX_NORMAL
#define PTHREAD_MUTEX_ERRORCHECK __POSIX_PTHREAD_MUTEX_ERRORCHECK
#define PTHREAD_MUTEX_RECURSIVE __POSIX_PTHREAD_MUTEX_RECURSIVE
#define PTHREAD_MUTEX_DEFAULT __POSIX_PTHREAD_MUTEX_DEFAULT

#define PTHREAD_MUTEX_STALLED __POSIX_PTHREAD_MUTEX_STALLED
#define PTHREAD_MUTEX_ROBUST __POSIX_PTHREAD_MUTEX_ROBUST

#define PTHREAD_PRIO_NONE __POSIX_PTHREAD_PRIO_NONE
#define PTHREAD_PRIO_INHERIT __POSIX_PTHREAD_PRIO_INHERIT
#define PTHREAD_PRIO_PROTECT __POSIX_PTHREAD_PRIO_PROTECT

#pragma GCC diagnostic push
#if defined(__GNUC__) && !defined(__clang__) // GCC only.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#endif // defined(__GNUC__) && !defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  int
  pthread_mutexattr_init (pthread_mutexattr_t* attr);

  int
  pthread_mutexattr_destroy (pthread_mutexattr_t* attr);

  int
  pthread_mutexattr_gettype (const pthread_mutexattr_t* attr, int* type);

  int
  pthread_mutexattr_settype (pthread_mutexattr_t* attr, int type);

  int
  pthread_mutexattr_getprotocol (const pthread_mutexattr_t* attr,
                                 int* protocol);

  int
  pthread_mutexattr_setprotocol (pthread_mutexattr_t* attr, int protocol);

  int
  pthread_mutexattr_getrobust (const pthread_mutexattr_t* attr, int* robust);

  int
  pthread_mutexattr_setrobust (pthread_mutexattr_t* attr, int robust);

  int
  pthread_mutexattr_getprioceiling (const pthread_mutexattr_t* attr,
                                    int* prioceiling);

  int
  pthread_mutexattr_setprioceiling (pthread_mutexattr_t* attr,
                                    int prioceiling);

  int
  pthread_mutex_getprioceiling (const pthread_mutex_t* mutex,
                                int* prioceiling);

  int
  pthread_mutex_setprioceiling (pthread_mutex_t* mutex, int prioceiling,
                                int* old_ceiling);

  int
  pthread_mutex_consistent (pthread_mutex_t* mutex);

  int
  pthread_mutex_init (pthread_mutex_t* mutex, const pthread_mutexattr_t* attr);

  int
  pthread_mutex_destroy (pthread_mutex_t* mutex);

  int
  pthread_mutex_lock (pthread_mutex_t* mutex);

  int
  pthread_mutex_trylock (pthread_mutex_t* mutex);

  int
  pthread_mutex_unlock (pthread_mutex_t* mutex);

  int
  pthread_mutex_timedlock (pthread_mutex_t* mutex,
                           const struct timespec* abstime);

  int
  pthread_mutex_clocklock (pthread_mutex_t* mutex, clockid_t clock_id,
                           const struct timespec* abstime);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#else

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wgnu-include-next"
#endif
#include_next <pthread.h>
#pragma GCC diagnostic pop

#endif /* defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_STANDARD_PTHREAD_H_ */

// ----------------------------------------------------------------------------
