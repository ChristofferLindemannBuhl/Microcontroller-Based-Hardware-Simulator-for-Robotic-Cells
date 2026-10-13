#include "programs.h"
#include "menu.h"
#include "plc_io.h"
#include "program_timer.h"

static const ProgramSettingOption_t gripper_boolean_options[] = {
    {"ON", 1}, {"OFF", 0}
};
static const ProgramSettingOption_t gripper_numeric_options[] = {
    {"0", 0}, {"10", 10}, {"20", 20}, {"30", 30}
};

const ProgramSettingDescriptor_t Gripper_Settings[GRIPPER_SETTING_COUNT] = {
    {"Setting1", gripper_boolean_options, 2, 0},
    {"Setting2", gripper_boolean_options, 2, 0},
    {"Setting3", gripper_boolean_options, 2, 0},
    {"Setting4", gripper_boolean_options, 2, 0},
    {"Setting5", gripper_boolean_options, 2, 0},
    {"Setting6", gripper_numeric_options, 4, 0},
    {"Setting7", gripper_numeric_options, 4, 0}
};

static volatile uint8_t output1_state;
static ProgramTimer_t output_toggle_timer;

void Gripper_Init(void)
{
    output1_state = 1;
    PlcIo_WriteOutput(1, output1_state);
    ProgramTimer_Start(&output_toggle_timer);
    Menu_RequestRedraw();
}

void Gripper_Process(void)
{
    if (ProgramTimer_Expired(&output_toggle_timer, 1000U)) {
        output1_state = !output1_state;
        PlcIo_WriteOutput(1, output1_state);
        ProgramTimer_Start(&output_toggle_timer);
        Menu_RequestRedraw();
    }
}

uint8_t Gripper_GetOutput1(void)
{
    return output1_state;
}
