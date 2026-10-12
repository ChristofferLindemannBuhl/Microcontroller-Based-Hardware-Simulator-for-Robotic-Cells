#include "programs.h"
#include "menu.h"
#include "plc_io.h"
#include "program_timer.h"

static const ProgramSettingOption_t door_template_boolean_options[] = {
    {"ON", 1}, {"OFF", 0}
};
static const ProgramSettingOption_t door_template_numeric_options[] = {
    {"0", 0}, {"10", 10}, {"20", 20}, {"30", 30}
};

const ProgramSettingDescriptor_t DoorTemplate_Settings[DOOR_SETTING_COUNT] = {
    {"Setting1", door_template_boolean_options, 2, 0},
    {"Setting2", door_template_boolean_options, 2, 0},
    {"Setting3", door_template_boolean_options, 2, 0},
    {"Setting4", door_template_boolean_options, 2, 0},
    {"Setting5", door_template_boolean_options, 2, 0},
    {"Setting6", door_template_numeric_options, 4, 0},
    {"Setting7", door_template_numeric_options, 4, 0}
};

static volatile uint8_t output_states[8];
static volatile uint8_t input_states[8];
static ProgramTimer_t output_toggle_timer;

void DoorTemplate_Init(void)
{
    // Initialize all 8 inputs and outputs (1-based PLC indexing)
    for (uint8_t i = 0; i < 8; i++) {
        input_states[i] = PlcIo_ReadInput(i + 1);
        output_states[i] = 1;
        PlcIo_WriteOutput(i + 1, output_states[i]);
    }
    ProgramTimer_Start(&output_toggle_timer);
    Menu_RequestRedraw();
}

void DoorTemplate_Process(void)
{
    uint8_t input_changed = 0;

    // Check all 8 inputs for state changes
    for (uint8_t i = 0; i < 8; i++) {
        const uint8_t current_input_state = PlcIo_ReadInput(i + 1);
        if (current_input_state != input_states[i]) {
            input_states[i] = current_input_state;
            input_changed = 1;
        }
    }

    if (input_changed) {
        Menu_RequestRedraw();
    }

    // Toggle all 8 outputs periodically
    if (ProgramTimer_Expired(&output_toggle_timer, 1000U)) {
        for (uint8_t i = 0; i < 8; i++) {
            output_states[i] = !output_states[i];
            PlcIo_WriteOutput(i + 1, output_states[i]);
        }
        ProgramTimer_Start(&output_toggle_timer);
        Menu_RequestRedraw();
    }
}

uint8_t DoorTemplate_GetOutput(uint8_t output_num)
{
    if (output_num < 1 || output_num > 8) {
        return 0;
    }

    return output_states[output_num - 1];
}

uint8_t DoorTemplate_GetInput(uint8_t input_num)
{
    if (input_num < 1 || input_num > 8) {
        return 0;
    }

    return input_states[input_num - 1];
}
