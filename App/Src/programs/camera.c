#include "programs.h"
#include "cmsis_os2.h"
#include "main.h"
#include "menu.h"

static volatile uint32_t recording_seconds;
static uint32_t last_recording_tick;

void Camera_Init(void)
{
    recording_seconds = 0;
    last_recording_tick = osKernelGetTickCount();
}

void Camera_Process(void)
{
    const uint32_t tick_frequency = osKernelGetTickFreq();
    const uint32_t current_tick = osKernelGetTickCount();
    uint8_t recording_time_changed = 0;

    if (tick_frequency == 0) {
        Error_Handler();
        return;
    }

    while ((uint32_t)(current_tick - last_recording_tick) >= tick_frequency) {
        last_recording_tick += tick_frequency;
        recording_seconds++;
        recording_time_changed = 1;
    }

    if (recording_time_changed) {
        Menu_RequestRedraw();
    }
}

uint32_t Camera_GetRecordingSeconds(void)
{
    return recording_seconds;
}