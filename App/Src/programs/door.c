#include "programs.h"
#include "menu.h"
#include "plc_io.h"

static const ProgramSettingOption_t door_boolean_options[] = {
    {"ON", 1}, {"OFF", 0}
};
static const ProgramSettingOption_t door_numeric_options[] = {
    {"0", 0}, {"10", 10}, {"20", 20}, {"30", 30}
};

const ProgramSettingDescriptor_t Door_Settings[DOOR_SETTING_COUNT] = {
    {"Setting1", door_boolean_options, 2, 0},
    {"Setting2", door_boolean_options, 2, 0},
    {"Setting3", door_boolean_options, 2, 0},
    {"Setting4", door_boolean_options, 2, 0},
    {"Setting5", door_boolean_options, 2, 0},
    {"Setting6", door_numeric_options, 4, 0},
    {"Setting7", door_numeric_options, 4, 0}
};

static volatile uint8_t input1_state;

void Door_Init(void)
{
    input1_state = PlcIo_ReadInput(1);
}

void Door_Process(void)
{
    const uint8_t current_state = PlcIo_ReadInput(1);

    if (current_state != input1_state) {
        input1_state = current_state;
        Menu_RequestRedraw();
    }
}

uint8_t Door_GetInput1(void)
{
    return input1_state;
}
