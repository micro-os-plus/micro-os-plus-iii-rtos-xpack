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

#include <cmsis-plus/posix-layer/pthread.h>
#include <cmsis-plus/rtos/os.h>

#include <cerrno>

// ----------------------------------------------------------------------------

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
#endif // defined(__clang__)

// ----------------------------------------------------------------------------

using namespace os;

// The values of the layer are those of the core.
static_assert (__POSIX_PTHREAD_MUTEX_NORMAL == rtos::mutex::type::normal,
               "the mutex types must match");
static_assert (__POSIX_PTHREAD_MUTEX_ERRORCHECK
                   == rtos::mutex::type::errorcheck,
               "the mutex types must match");
static_assert (__POSIX_PTHREAD_MUTEX_RECURSIVE == rtos::mutex::type::recursive,
               "the mutex types must match");
static_assert (__POSIX_PTHREAD_PRIO_NONE == rtos::mutex::protocol::none,
               "the mutex protocols must match");
static_assert (__POSIX_PTHREAD_PRIO_INHERIT == rtos::mutex::protocol::inherit,
               "the mutex protocols must match");
static_assert (__POSIX_PTHREAD_PRIO_PROTECT == rtos::mutex::protocol::protect,
               "the mutex protocols must match");

// ----------------------------------------------------------------------------

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wreserved-macro-identifier"
#endif // defined(__clang__)

extern "C"
{
  /**
   * @brief Initialise a mutex attributes object.
   * @param [out] attr Pointer to the attributes object.
   * @retval 0 The attributes were initialised.
   * @retval EINVAL The pointer is null.
   *
   * @details
   * The attributes have the type `PTHREAD_MUTEX_DEFAULT` and the protocol
   * `PTHREAD_PRIO_NONE`, as POSIX requires; the core default protocol is
   * `inherit`, so it is always set explicitly by the layer.
   */
  int
  __posix_pthread_mutexattr_init (__posix_pthread_mutexattr_t* attr)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }

    attr->type = __POSIX_PTHREAD_MUTEX_DEFAULT;
    attr->protocol = __POSIX_PTHREAD_PRIO_NONE;
    return 0;
  }

  /**
   * @brief Destroy a mutex attributes object.
   * @param [in,out] attr Pointer to the attributes object.
   * @retval 0 The attributes were destroyed.
   * @retval EINVAL The pointer is null.
   *
   * @details
   * The attributes object has no resources, so the function only checks
   * the pointer. A mutex which was initialised with the attributes does
   * not depend on them.
   */
  int
  __posix_pthread_mutexattr_destroy (__posix_pthread_mutexattr_t* attr)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }

    return 0;
  }

  /**
   * @brief Get the type of the mutex attributes.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] type Pointer where to store the type.
   * @retval 0 The type was stored.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * The type is one of `PTHREAD_MUTEX_NORMAL`, `PTHREAD_MUTEX_ERRORCHECK`,
   * and `PTHREAD_MUTEX_RECURSIVE`.
   */
  int
  __posix_pthread_mutexattr_gettype (const __posix_pthread_mutexattr_t* attr,
                                     int* type)
  {
    if (attr == nullptr || type == nullptr)
      {
        return EINVAL;
      }

    *type = attr->type;
    return 0;
  }

  /**
   * @brief Set the type of the mutex attributes.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] type The type of the mutex.
   * @retval 0 The type was set.
   * @retval EINVAL The pointer is null, or the type is not valid.
   *
   * @details
   * The type is one of `PTHREAD_MUTEX_NORMAL`, `PTHREAD_MUTEX_ERRORCHECK`,
   * and `PTHREAD_MUTEX_RECURSIVE`.
   */
  int
  __posix_pthread_mutexattr_settype (__posix_pthread_mutexattr_t* attr,
                                     int type)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }

    if (type != __POSIX_PTHREAD_MUTEX_NORMAL
        && type != __POSIX_PTHREAD_MUTEX_ERRORCHECK
        && type != __POSIX_PTHREAD_MUTEX_RECURSIVE)
      {
        return EINVAL;
      }

    attr->type = type;
    return 0;
  }

  /**
   * @brief Get the protocol of the mutex attributes.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] protocol Pointer where to store the protocol.
   * @retval 0 The protocol was stored.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * The protocol is one of `PTHREAD_PRIO_NONE`, `PTHREAD_PRIO_INHERIT`,
   * and `PTHREAD_PRIO_PROTECT`.
   */
  int
  __posix_pthread_mutexattr_getprotocol (
      const __posix_pthread_mutexattr_t* attr, int* protocol)
  {
    if (attr == nullptr || protocol == nullptr)
      {
        return EINVAL;
      }

    *protocol = attr->protocol;
    return 0;
  }

  /**
   * @brief Set the protocol of the mutex attributes.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] protocol The protocol of the mutex.
   * @retval 0 The protocol was set.
   * @retval EINVAL The pointer is null, or the protocol is not valid.
   *
   * @details
   * The protocol is one of `PTHREAD_PRIO_NONE`, `PTHREAD_PRIO_INHERIT`,
   * and `PTHREAD_PRIO_PROTECT`. The priority ceiling of a mutex with the
   * protocol `PTHREAD_PRIO_PROTECT` is the highest priority, until the
   * attributes for it are added to the layer.
   */
  int
  __posix_pthread_mutexattr_setprotocol (__posix_pthread_mutexattr_t* attr,
                                         int protocol)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }

    if (protocol != __POSIX_PTHREAD_PRIO_NONE
        && protocol != __POSIX_PTHREAD_PRIO_INHERIT
        && protocol != __POSIX_PTHREAD_PRIO_PROTECT)
      {
        return EINVAL;
      }

    attr->protocol = protocol;
    return 0;
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/pthread-mutexattr-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
