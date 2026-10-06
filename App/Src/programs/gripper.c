#include "programs.h"
#include "menu.h"
#include "plc_io.h"
#include "program_timer.h"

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
