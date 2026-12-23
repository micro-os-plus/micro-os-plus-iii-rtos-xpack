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

#ifndef CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS_SIGNAL_H_
#define CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS_SIGNAL_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#include <cmsis-plus/os-versions.h>

/**
 * @file
 * @brief Replacement of the `<sys/signal.h>` header of newlib.
 *
 * @details
 * Newlib adds the members `sigev_notify_function` and
 * `sigev_notify_attributes` to `struct sigevent` only if `_POSIX_THREADS`
 * is defined, which the timers with the notification by thread need. When
 * the layer is enabled, this header defines it for the duration of the
 * header of the toolchain; otherwise it only forwards to it.
 */

#if defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD)

#if !defined(_POSIX_THREADS)
#define _POSIX_THREADS 200809L
#define CMSIS_PLUS_POSIX_LAYER_UNDEF_POSIX_THREADS
#endif

#endif /* defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD) */

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wgnu-include-next"
#endif
#include_next <sys/signal.h>
#pragma GCC diagnostic pop

#if defined(CMSIS_PLUS_POSIX_LAYER_UNDEF_POSIX_THREADS)
#undef _POSIX_THREADS
#undef CMSIS_PLUS_POSIX_LAYER_UNDEF_POSIX_THREADS
#endif

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS_SIGNAL_H_ */

// ----------------------------------------------------------------------------
