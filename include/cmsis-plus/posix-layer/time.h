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

#ifndef CMSIS_PLUS_POSIX_LAYER_TIME_H_
#define CMSIS_PLUS_POSIX_LAYER_TIME_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

#include <cmsis-plus/posix-layer/types.h>

#include <stdint.h>
#include <sys/types.h>
#include <time.h>

/**
 * @file
 * @brief The clock functions of the POSIX layer.
 *
 * @details
 * `CLOCK_MONOTONIC` is `sysclock`, with a resolution of one tick;
 * `CLOCK_REALTIME` is `sysclock` plus an offset, which starts at zero, so
 * the time counts from the start until the application sets it with
 * `clock_settime()`. The other clocks are not supported.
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
   * @brief Get the time of a clock.
   * @param [in] clock_id The clock, `CLOCK_REALTIME` or `CLOCK_MONOTONIC`.
   * @param [out] tp Pointer where to store the time.
   * @retval 0 The time was stored.
   * @retval -1 The clock is not supported, or the pointer is null; `errno`
   *  is `EINVAL`.
   *
   * @details
   * The time has the resolution of one tick of `sysclock`.
   */
  int
  __posix_clock_gettime (clockid_t clock_id, struct timespec* tp);

  /**
   * @brief Get the resolution of a clock.
   * @param [in] clock_id The clock, `CLOCK_REALTIME` or `CLOCK_MONOTONIC`.
   * @param [out] res Pointer where to store the resolution, or null.
   * @retval 0 The resolution was stored.
   * @retval -1 The clock is not supported; `errno` is `EINVAL`.
   *
   * @details
   * The resolution is the duration of one tick of `sysclock`.
   */
  int
  __posix_clock_getres (clockid_t clock_id, struct timespec* res);

  /**
   * @brief Set the time of a clock.
   * @param [in] clock_id The clock, only `CLOCK_REALTIME`.
   * @param [in] tp Pointer to the new time.
   * @retval 0 The time was set.
   * @retval -1 The clock cannot be set, or the time is not valid; `errno`
   *  is `EINVAL`.
   *
   * @details
   * The function changes the offset between `CLOCK_REALTIME` and
   * `sysclock`; `CLOCK_MONOTONIC` cannot be set.
   */
  int
  __posix_clock_settime (clockid_t clock_id, const struct timespec* tp);

  /**
   * @brief Convert an absolute time to a time stamp of `sysclock`.
   * @param [in] clock_id The clock of the absolute time.
   * @param [in] abstime Pointer to the absolute time.
   * @param [out] timestamp Pointer where to store the time stamp.
   * @retval 0 The time stamp was stored.
   * @retval EINVAL The clock is not supported, or the time is not valid.
   *
   * @details
   * Not a function of POSIX; used by the layer to convert the deadlines
   * of the timed functions. The result is rounded up to a whole tick, so
   * the deadline is never earlier than requested, and a time before the
   * start gives zero.
   */
  int
  __posix_timespec_to_timestamp (clockid_t clock_id,
                                 const struct timespec* abstime,
                                 uint64_t* timestamp);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_TIME_H_ */

// ----------------------------------------------------------------------------
