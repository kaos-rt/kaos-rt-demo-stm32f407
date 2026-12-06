/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * KAOS-RT time source for STM32F407 using TIM2.
 *
 * TIM2 provides microsecond uptime and 8 us logical ticks.
 * Service the update IRQ within one counter cycle. Time readers run
 * in the foreground because HAL clears UIF before the callback
 * updates the overflow count.
 */

#include "fsm.h"

extern TIM_HandleTypeDef htim2;

#define TIM2_LOGICAL_TICK_SHIFT 3U

FSM_STATIC_ASSERT(
    FSM_TICK_FREQ_HZ == (FSM_PORT_TIME_SOURCE_HZ >> TIM2_LOGICAL_TICK_SHIFT),
    "This demo requires a logical tick of 8 microseconds");

static volatile uint32_t tim2_overflow_count;

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim == &htim2)
    {
        ++tim2_overflow_count;
    }
}

uint64_t port_uptime_usec(void)
{
    const fsm_irq_state_t irq_state = fsm_port_irq_save();
    uint32_t overflow_count = tim2_overflow_count;
    uint32_t counter = __HAL_TIM_GET_COUNTER(&htim2);

    if (__HAL_TIM_GET_FLAG(&htim2, TIM_FLAG_UPDATE) != 0U)
    {
        /* Read CNT again in case it wrapped after the first read. */
        counter = __HAL_TIM_GET_COUNTER(&htim2);
        ++overflow_count;
    }

    fsm_port_irq_restore(irq_state);

    return ((uint64_t)overflow_count << 32) | counter;
}

fsm_time_t fsm_port_time_now(void)
{
    return (fsm_time_t){ .ticks = (uint32_t)(port_uptime_usec() >> TIM2_LOGICAL_TICK_SHIFT) };
}
