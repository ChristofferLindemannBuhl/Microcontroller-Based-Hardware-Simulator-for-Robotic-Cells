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

static volatile uint8_t output1_state;
static volatile uint8_t input1_state;
static ProgramTimer_t output_toggle_timer;

void DoorTemplate_Init(void)
{
    input1_state = PlcIo_ReadInput(1);
    output1_state = 1;
    PlcIo_WriteOutput(1, output1_state);
    ProgramTimer_Start(&output_toggle_timer);
    Menu_RequestRedraw();
}

void DoorTemplate_Process(void)
{
    const uint8_t current_input1_state = PlcIo_ReadInput(1);
    if (current_input1_state != input1_state) {
        input1_state = current_input1_state;
        Menu_RequestRedraw();
    }

    if (ProgramTimer_Expired(&output_toggle_timer, 1000U)) {
        output1_state = !output1_state;
        PlcIo_WriteOutput(1, output1_state);
        ProgramTimer_Start(&output_toggle_timer);
        Menu_RequestRedraw();
    }
}

uint8_t DoorTemplate_GetOutput1(void)
{
    return output1_state;
}

uint8_t DoorTemplate_GetInput1(void)
{
    return input1_state;
}
