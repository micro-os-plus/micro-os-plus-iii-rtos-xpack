/*
 * This file is part of the µOS++ project (https://micro-os-plus.github.io/).
 * Copyright (c) 2016-2026 Liviu Ionescu. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose is hereby granted, under the terms of the MIT license.
 *
 * If a copy of the license was not distributed with this file, it can be
 * obtained from https://opensource.org/licenses/mit.
 */

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wempty-translation-unit"
#endif

// ----------------------------------------------------------------------------

#if defined(TRACE)

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_USE_TRACE_SEGGER_RTT)

#include <cmsis-plus/rtos/os.h>
#include <cmsis-plus/diag/trace.h>

#include "SEGGER_RTT.h"

// ----------------------------------------------------------------------------

namespace os
{
  namespace trace
  {
    // --------------------------------------------------------------------

    void
    initialize (void)
    {
      SEGGER_RTT_Init ();

      // Allow the J-Link to read the RTT buffer while the core sleeps,
      // as far as this can be done without knowing the device.
      os_port_debug_keep_accessible ();
    }

    // --------------------------------------------------------------------

    ssize_t
    write (const void* buf, std::size_t nbyte)
    {
      if (buf == nullptr || nbyte == 0)
        {
          return 0;
        }

      if (nbyte > BUFFER_SIZE_UP)
        {
          return 0;
        }

      ssize_t ret;

      // SEGGER provides a `SEGGER_RTT_Write()` which implements locking
      // with its own `SEGGER_RTT_MAX_INTERRUPT_PRIORITY`.
      // For consistency with µOS++ interrupt handling, a µOS++ critical
      // section is preferred.
      // rtos::interrupts::critical_section ics;
      // ret = static_cast<ssize_t> (SEGGER_RTT_WriteNoLock (0, buf, nbyte));
      ret = static_cast<ssize_t> (SEGGER_RTT_Write (0, buf, nbyte));

      return ret;
    }

    void
    flush (void)
    {
      // Busy wait until all data is sent.
      while (SEGGER_RTT_HasData (0) != 0)
        {
        }
    }

  } /* namespace trace */
} /* namespace os */

#endif /* defined(OS_USE_TRACE_SEGGER_RTT) */
#endif /* defined(TRACE) */
