#include "programs.h"
#include "menu.h"
#include "plc_io.h"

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
