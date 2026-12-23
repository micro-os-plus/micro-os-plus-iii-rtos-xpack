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

#ifndef CMSIS_PLUS_POSIX_LAYER_REDEFINITIONS_H_
#define CMSIS_PLUS_POSIX_LAYER_REDEFINITIONS_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

#include <cmsis-plus/posix-layer/pthread.h>
#include <cmsis-plus/posix-layer/time.h>
#include <cmsis-plus/posix-layer/types.h>

/**
 * @file
 * @brief Standard names mapped to the prefixed names of the POSIX layer.
 *
 * @details
 * For the tests on a host, whose C library defines the standard names with
 * other sizes and values, this header must be included **after** the
 * system headers. It defines macros that map the standard types,
 * functions, constants, and initialisers to the prefixed ones, so that
 * the code written with the standard names uses the layer.
 */

#define pthread_mutex_t __posix_pthread_mutex_t
#define pthread_mutexattr_t __posix_pthread_mutexattr_t

#undef PTHREAD_MUTEX_INITIALIZER
#define PTHREAD_MUTEX_INITIALIZER __POSIX_PTHREAD_MUTEX_INITIALIZER

#undef PTHREAD_MUTEX_NORMAL
#undef PTHREAD_MUTEX_ERRORCHECK
#undef PTHREAD_MUTEX_RECURSIVE
#undef PTHREAD_MUTEX_DEFAULT
#define PTHREAD_MUTEX_NORMAL __POSIX_PTHREAD_MUTEX_NORMAL
#define PTHREAD_MUTEX_ERRORCHECK __POSIX_PTHREAD_MUTEX_ERRORCHECK
#define PTHREAD_MUTEX_RECURSIVE __POSIX_PTHREAD_MUTEX_RECURSIVE
#define PTHREAD_MUTEX_DEFAULT __POSIX_PTHREAD_MUTEX_DEFAULT

// Some hosts (macOS) do not define the robust mutex constants.
#undef PTHREAD_MUTEX_STALLED
#undef PTHREAD_MUTEX_ROBUST
#define PTHREAD_MUTEX_STALLED __POSIX_PTHREAD_MUTEX_STALLED
#define PTHREAD_MUTEX_ROBUST __POSIX_PTHREAD_MUTEX_ROBUST

#undef PTHREAD_PRIO_NONE
#undef PTHREAD_PRIO_INHERIT
#undef PTHREAD_PRIO_PROTECT
#define PTHREAD_PRIO_NONE __POSIX_PTHREAD_PRIO_NONE
#define PTHREAD_PRIO_INHERIT __POSIX_PTHREAD_PRIO_INHERIT
#define PTHREAD_PRIO_PROTECT __POSIX_PTHREAD_PRIO_PROTECT

#define pthread_mutexattr_init __posix_pthread_mutexattr_init
#define pthread_mutexattr_destroy __posix_pthread_mutexattr_destroy
#define pthread_mutexattr_gettype __posix_pthread_mutexattr_gettype
#define pthread_mutexattr_settype __posix_pthread_mutexattr_settype
#define pthread_mutexattr_getprotocol __posix_pthread_mutexattr_getprotocol
#define pthread_mutexattr_setprotocol __posix_pthread_mutexattr_setprotocol

#define pthread_mutexattr_getrobust __posix_pthread_mutexattr_getrobust
#define pthread_mutexattr_setrobust __posix_pthread_mutexattr_setrobust
#define pthread_mutexattr_getprioceiling \
  __posix_pthread_mutexattr_getprioceiling
#define pthread_mutexattr_setprioceiling \
  __posix_pthread_mutexattr_setprioceiling

#define pthread_mutex_getprioceiling __posix_pthread_mutex_getprioceiling
#define pthread_mutex_setprioceiling __posix_pthread_mutex_setprioceiling
#define pthread_mutex_consistent __posix_pthread_mutex_consistent

#define pthread_mutex_init __posix_pthread_mutex_init
#define pthread_mutex_destroy __posix_pthread_mutex_destroy
#define pthread_mutex_lock __posix_pthread_mutex_lock
#define pthread_mutex_trylock __posix_pthread_mutex_trylock
#define pthread_mutex_unlock __posix_pthread_mutex_unlock
#define pthread_mutex_timedlock __posix_pthread_mutex_timedlock
#define pthread_mutex_clocklock __posix_pthread_mutex_clocklock

// The identifiers of the clocks have other values on some hosts.
#undef CLOCK_REALTIME
#undef CLOCK_MONOTONIC
#define CLOCK_REALTIME static_cast<clockid_t> (__POSIX_CLOCK_REALTIME)
#define CLOCK_MONOTONIC static_cast<clockid_t> (__POSIX_CLOCK_MONOTONIC)

#define clock_gettime __posix_clock_gettime
#define clock_getres __posix_clock_getres
#define clock_settime __posix_clock_settime

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_REDEFINITIONS_H_ */

// ----------------------------------------------------------------------------
