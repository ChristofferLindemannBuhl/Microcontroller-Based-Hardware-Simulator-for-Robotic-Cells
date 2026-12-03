/**
 * @file program_settings.c
 * @brief Provides validated access to each program's setting definitions and selected options.
 */
#include "program_settings.h"
#include "main.h"
#include "programs.h"

typedef struct {
    const ProgramSettingDescriptor_t *settings;
    uint8_t count;
} ProgramSettingList_t;

static const ProgramSettingList_t program_setting_lists[PROGRAM_COUNT] = {
    {Machine_Settings, MACHINE_SETTING_COUNT},
    {Gripper_Settings, GRIPPER_SETTING_COUNT},
    {TestIo_Settings, IO_TEST_SETTING_COUNT}
};

static volatile uint8_t selected_options[PROGRAM_COUNT][PROGRAM_SETTINGS_MAX_COUNT];

/** Check that a program and setting index refer to a defined setting. */
static uint8_t ProgramSettings_Validate(ProgramId_t program, uint8_t setting)
{
    if ((uint8_t)program >= PROGRAM_COUNT ||
        setting >= program_setting_lists[program].count) {
        Error_Handler();
        return 0;
    }
    return 1;
}

/** Validate setting definitions and initialize every setting to its default option. */
void ProgramSettings_Init(void)
{
    // Visit each program; its definition list and setting count come from program_setting_lists.
    for (uint8_t program = 0; program < PROGRAM_COUNT; program++) {
        const ProgramSettingList_t list = program_setting_lists[program];

        // Reject empty lists and counts that cannot fit in selected_options.
        if (list.count == 0 || list.count > PROGRAM_SETTINGS_MAX_COUNT) {
            Error_Handler();
            return;
        }

        // Validate and initialize each setting belonging to this program.
        for (uint8_t setting = 0; setting < list.count; setting++) {
            // This points to the constant descriptor; the selected option is stored separately.
            const ProgramSettingDescriptor_t *descriptor = &list.settings[setting];

            // A setting needs a name, options, at least one choice, and a valid default index.
            if (descriptor->name == NULL || descriptor->options == NULL ||
                descriptor->option_count == 0 ||
                descriptor->default_option >= descriptor->option_count) {
                Error_Handler();
                return;
            }

            // Every option must have a label so the menu can display it.
            for (uint8_t option = 0; option < descriptor->option_count; option++) {
                if (descriptor->options[option].label == NULL) {
                    Error_Handler();
                    return;
                }
            }

            // Start this program's setting at its declared default option.
            selected_options[program][setting] = descriptor->default_option;
        }
    }
}

/** Return the number of settings defined for a program. */
uint8_t ProgramSettings_GetCount(ProgramId_t program)
{
    if ((uint8_t)program >= PROGRAM_COUNT) {
        Error_Handler();
        return 0;
    }
    return program_setting_lists[program].count;
}

/** Return a setting's display name. */
const char *ProgramSettings_GetName(ProgramId_t program, uint8_t setting)
{
    if (!ProgramSettings_Validate(program, setting)) {
        return "";
    }
    return program_setting_lists[program].settings[setting].name;
}

/** Return the selected option index for a setting. */
uint8_t ProgramSettings_GetOptionIndex(ProgramId_t program, uint8_t setting)
{
    if (!ProgramSettings_Validate(program, setting)) {
        return 0;
    }
    return selected_options[program][setting];
}

/** Return the number of available options for a setting. */
uint8_t ProgramSettings_GetOptionCount(ProgramId_t program, uint8_t setting)
{
    if (!ProgramSettings_Validate(program, setting)) {
        return 0;
    }
    return program_setting_lists[program].settings[setting].option_count;
}

/** Return the display label for a specified setting option. */
const char *ProgramSettings_GetOptionLabel(ProgramId_t program, uint8_t setting, uint8_t option)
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

/** Return the configured value of the currently selected option. */
int32_t ProgramSettings_GetValue(ProgramId_t program, uint8_t setting)
{
    if (!ProgramSettings_Validate(program, setting)) {
        return 0;
    }

    const ProgramSettingDescriptor_t *descriptor = &program_setting_lists[program].settings[setting];
    const uint8_t option = selected_options[program][setting];
    return descriptor->options[option].value;
}

/** Select a valid option for a setting. */
void ProgramSettings_SetOptionIndex(ProgramId_t program, uint8_t setting, uint8_t option)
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
