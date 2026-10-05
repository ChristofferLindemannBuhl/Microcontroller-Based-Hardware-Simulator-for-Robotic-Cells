#include "program_timer.h"
#include "cmsis_os2.h"
#include "main.h"
#include <stddef.h>

void ProgramTimer_Start(ProgramTimer_t *timer)
{
    if (timer == NULL) {
        Error_Handler();
        return;
    }

    timer->started_at = osKernelGetTickCount();
}

uint8_t ProgramTimer_Expired(const ProgramTimer_t *timer, uint32_t duration_ms)
{
    const uint32_t tick_frequency = osKernelGetTickFreq();

    if (timer == NULL || tick_frequency == 0U) {
        Error_Handler();
        return 0U;
    }

    const uint64_t duration_ticks =
        ((uint64_t)duration_ms * tick_frequency + 999U) / 1000U;

    if (duration_ticks > UINT32_MAX) {
        Error_Handler();
        return 0U;
    }

    return (uint32_t)(osKernelGetTickCount() - timer->started_at) >=
           (uint32_t)duration_ticks;
}
