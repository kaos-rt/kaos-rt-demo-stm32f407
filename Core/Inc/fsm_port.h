/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * KAOS-RT port for STM32F407 using STM32 HAL and CMSIS.
 *
 * CubeMX configures TIM2 as a free-running 1 MHz counter.
 * The port uses PRIMASK for critical sections and DWT for profiling.
 */

#ifndef FSM_PORT_H_
#define FSM_PORT_H_

#include <stdint.h>

#include "stm32f4xx_hal.h"
#include "fsm_config.h"

#define FSM_PORT_WEAK __attribute__((weak))

#if defined(FSM_PORT_BITBAND_EVENTS) && (FSM_PORT_BITBAND_EVENTS != 0) && (FSM_PROFILE_ENABLE == 0) && (!defined(FSM_PORT_ATOMIC_EVENTS) || (FSM_PORT_ATOMIC_EVENTS == 0))
#define FSM_PORT_EVENT_TABLE_ATTR __attribute__((section(".bss.kaos_events")))
#define FSM_PORT_HAS_SINGLE_EVENT_POST 1

/* Defined by the linker script that places the event table in SRAM1/SRAM2. */
extern const char __kaos_bitband_alias_base[];

static inline void fsm_port_post_single_event(volatile uint32_t *pending, uint32_t event)
{
    const uintptr_t offset = (uintptr_t)pending - SRAM_BASE;
    const uintptr_t alias = (uintptr_t)__kaos_bitband_alias_base + (offset << 5U) + (event << 2U);

    /* Keep earlier application writes before publishing the event. */
    __COMPILER_BARRIER();
    *(volatile uint32_t *)alias = UINT32_C(1);
}
#endif

typedef uint32_t fsm_irq_state_t;

#ifdef __cplusplus
extern "C" {
#endif

/* Called by start_fsm() after the application configures TIM2. */
void fsm_port_time_init(void);

/* Read elapsed microseconds since TIM2 was started. Foreground only. */
uint64_t port_uptime_usec(void);
fsm_time_t fsm_port_time_now(void);

#ifdef __cplusplus
}
#endif

static inline fsm_irq_state_t fsm_port_irq_save(void)
{
    const fsm_irq_state_t state = __get_PRIMASK();

    __disable_irq();
    return state;
}

static inline void fsm_port_irq_restore(fsm_irq_state_t state)
{
    __set_PRIMASK(state);
}

#if (FSM_PROFILE_ENABLE != 0)

typedef uint32_t fsm_profile_tick_t;

static inline void fsm_port_profile_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = UINT32_C(0);
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static inline fsm_profile_tick_t fsm_port_profile_now(void)
{
    return DWT->CYCCNT;
}

#endif /* FSM_PROFILE_ENABLE */

#endif /* FSM_PORT_H_ */
