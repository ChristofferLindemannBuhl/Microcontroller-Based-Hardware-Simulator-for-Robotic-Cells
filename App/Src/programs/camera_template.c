#include "programs.h"
#include "cmsis_os2.h"
#include "main.h"
#include "menu.h"

static const ProgramSettingOption_t camera_boolean_options[] = {
    {"ON", 1}, {"OFF", 0}
};
static const ProgramSettingOption_t camera_numeric_options[] = {
    {"0", 0}, {"10", 10}, {"20", 20}, {"30", 30}
};

const ProgramSettingDescriptor_t CameraTemplate_Settings[CAMERA_SETTING_COUNT] = {
    {"Setting1", camera_boolean_options, 2, 0},
    {"Setting2", camera_boolean_options, 2, 0},
    {"Setting3", camera_boolean_options, 2, 0},
    {"Setting4", camera_boolean_options, 2, 0},
    {"Setting5", camera_boolean_options, 2, 0},
    {"Setting6", camera_numeric_options, 4, 0},
    {"Setting7", camera_numeric_options, 4, 0}
};

static volatile uint32_t recording_seconds;
static uint32_t last_recording_tick;

void CameraTemplate_Init(void)
{
    recording_seconds = 0;
    last_recording_tick = osKernelGetTickCount();
}

void CameraTemplate_Process(void)
{
    const int32_t setting1 = ProgramSettings_GetValue(PROGRAM_CAMERA_TEMPLATE, 0);
    const int32_t setting6 = ProgramSettings_GetValue(PROGRAM_CAMERA_TEMPLATE, 5);

    (void)setting1;
    (void)setting6;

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

uint32_t CameraTemplate_GetRecordingSeconds(void)
{
    return recording_seconds;
}