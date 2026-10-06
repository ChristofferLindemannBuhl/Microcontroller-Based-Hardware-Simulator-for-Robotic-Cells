#include "program_settings.h"
#include "main.h"
#include "programs.h"

typedef struct {
    const ProgramSettingDescriptor_t *settings;
    uint8_t count;
} ProgramSettingList_t;

static const ProgramSettingList_t program_setting_lists[PROGRAM_COUNT] = {
    {Gripper_Settings, GRIPPER_SETTING_COUNT},
    {DoorTemplate_Settings, DOOR_SETTING_COUNT},
    {CameraTemplate_Settings, CAMERA_SETTING_COUNT},
    {Machine_Settings, MACHINE_SETTING_COUNT}
};

static volatile uint8_t selected_options[PROGRAM_COUNT][PROGRAM_SETTINGS_MAX_COUNT];

static uint8_t ProgramSettings_Validate(ProgramId_t program, uint8_t setting)
{
    if ((uint8_t)program >= PROGRAM_COUNT ||
        setting >= program_setting_lists[program].count) {
        Error_Handler();
        return 0;
    }
    return 1;
}

void ProgramSettings_Init(void)
{
    for (uint8_t program = 0; program < PROGRAM_COUNT; program++) {
        const ProgramSettingList_t list = program_setting_lists[program];

        if (list.count == 0 || list.count > PROGRAM_SETTINGS_MAX_COUNT) {
            Error_Handler();
            return;
        }

        for (uint8_t setting = 0; setting < list.count; setting++) {
            const ProgramSettingDescriptor_t *descriptor = &list.settings[setting];

            if (descriptor->name == NULL || descriptor->options == NULL ||
                descriptor->option_count == 0 ||
                descriptor->default_option >= descriptor->option_count) {
                Error_Handler();
                return;
            }
            for (uint8_t option = 0; option < descriptor->option_count; option++) {
                if (descriptor->options[option].label == NULL) {
                    Error_Handler();
                    return;
                }
            }
            selected_options[program][setting] = descriptor->default_option;
        }
    }
}

uint8_t ProgramSettings_GetCount(ProgramId_t program)
{
    if ((uint8_t)program >= PROGRAM_COUNT) {
        Error_Handler();
        return 0;
    }
    return program_setting_lists[program].count;
}

const char *ProgramSettings_GetName(ProgramId_t program, uint8_t setting)
{
    if (!ProgramSettings_Validate(program, setting)) {
        return "";
    }
    return program_setting_lists[program].settings[setting].name;
}

uint8_t ProgramSettings_GetOptionIndex(ProgramId_t program, uint8_t setting)
{
    if (!ProgramSettings_Validate(program, setting)) {
        return 0;
    }
    return selected_options[program][setting];
}

uint8_t ProgramSettings_GetOptionCount(ProgramId_t program, uint8_t setting)
{
    if (!ProgramSettings_Validate(program, setting)) {
        return 0;
    }
    return program_setting_lists[program].settings[setting].option_count;
}

const char *ProgramSettings_GetOptionLabel(ProgramId_t program, uint8_t setting,
                                           uint8_t option)
{
    if (!ProgramSettings_Validate(program, setting)) {
        return "";
    }

    const ProgramSettingDescriptor_t *descriptor =
        &program_setting_lists[program].settings[setting];
    if (option >= descriptor->option_count) {
        Error_Handler();
        return "";
    }
    return descriptor->options[option].label;
}

int32_t ProgramSettings_GetValue(ProgramId_t program, uint8_t setting)
{
    if (!ProgramSettings_Validate(program, setting)) {
        return 0;
    }

    const ProgramSettingDescriptor_t *descriptor =
        &program_setting_lists[program].settings[setting];
    const uint8_t option = selected_options[program][setting];
    return descriptor->options[option].value;
}

void ProgramSettings_SetOptionIndex(ProgramId_t program, uint8_t setting,
                                    uint8_t option)
{
    if (!ProgramSettings_Validate(program, setting)) {
        return;
    }

    if (option >= program_setting_lists[program].settings[setting].option_count) {
        Error_Handler();
        return;
    }
    selected_options[program][setting] = option;
}
