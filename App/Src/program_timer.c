/**
 * @file program_timer.c
 * @brief Provides pauseable software timers for program logic.
 *
 * Each timer stores timestamps from the CMSIS-RTOS kernel tick count instead
 * of configuring a dedicated hardware timer peripheral. The RTOS tick is
 * ultimately driven by hardware, but these timers track elapsed time in
 * software and do not reserve a hardware timer for each program timer.
 */
#include "program_timer.h"
#include "cmsis_os2.h"
#include "main.h"
#include <stddef.h>

/** Start a timer from the current RTOS tick and clear its paused state. */
void ProgramTimer_Start(ProgramTimer_t *timer)
{
    if (timer == NULL) {
        Error_Handler();
        return;
    }

    timer->started_at = osKernelGetTickCount();
    timer->paused = 0U;
}

/** Check whether the requested duration has elapsed, including while paused. */
uint8_t ProgramTimer_Expired(const ProgramTimer_t *timer, uint32_t duration_ms)
{
    const uint32_t tick_frequency = osKernelGetTickFreq();

    if (timer == NULL || tick_frequency == 0U) {
        Error_Handler();
        return 0U;
    }

    // Round up so a duration is not reported expired before its full time passes.
    const uint64_t duration_ticks = ((uint64_t)duration_ms * tick_frequency + 999U) / 1000U;

    if (duration_ticks > UINT32_MAX) {
        Error_Handler();
        return 0U;
    }

    const uint32_t now = timer->paused
        ? timer->paused_at
        : osKernelGetTickCount();

    // Unsigned subtraction also handles the RTOS tick counter wrapping around.
    return (uint32_t)(now - timer->started_at) >= (uint32_t)duration_ticks;
}

/** Freeze the timer's elapsed time at the current RTOS tick. */
void ProgramTimer_Pause(ProgramTimer_t *timer)
{
    if (timer == NULL) {
        Error_Handler();
        return;
    }

    if (timer->paused == 0U) {
        timer->paused_at = osKernelGetTickCount();
        timer->paused = 1U;
    }
}

/** Resume a paused timer without counting the time spent paused. */
void ProgramTimer_Resume(ProgramTimer_t *timer)
{
    if (timer == NULL) {
        Error_Handler();
        return;
    }

    if (timer->paused != 0U) {
        // Shift the start tick forward by the paused interval to preserve elapsed time.
        timer->started_at += (uint32_t)(osKernelGetTickCount() - timer->paused_at);
        timer->paused = 0U;
    }
}
