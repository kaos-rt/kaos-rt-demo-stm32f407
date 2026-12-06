/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * State machines and events for the STM32F407 uptime demo.
 */

#ifndef FSM_INSTANCE_H_
#define FSM_INSTANCE_H_

#include <stdint.h>

/* Application-owned static slots; lower values run earlier in each dispatcher pass. */
typedef enum
{
    FSM_Uptime,

    FSM_LAST
} fsm_id_t;

/* Event indices map directly to the per-FSM 32-bit event bitmap. */
typedef enum
{
    Sys_Timeout = 0,
#if (KAOS_PRINTF_UART != 0)
    Sys_UartTxDone,
#endif

    FSM_EVENT_COUNT
} fsm_event_t;

#endif /* FSM_INSTANCE_H_ */
