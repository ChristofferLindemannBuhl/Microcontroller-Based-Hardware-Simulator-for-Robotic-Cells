#include "programs.h"
#include "button.h"
#include "menu.h"
#include "main.h"
#include "plc_io.h"
#include "program_settings.h"
#include "program_timer.h"

enum {
    GRIPPER_SETTING_START_POSITION,
    GRIPPER_SETTING_PART,
    GRIPPER_SETTING_OPEN_TIME,
    GRIPPER_SETTING_CLOSE_TIME
};

enum {
    GRIPPER_INPUT_ACTIVATE = 1,
    GRIPPER_INPUT_DEACTIVATE = 2
};

enum {
    GRIPPER_OUTPUT_OPEN = 1,
    GRIPPER_OUTPUT_CLOSED_WITH_PART = 2,
    GRIPPER_OUTPUT_CLOSED_WITHOUT_PART = 3
};

typedef enum {
    GRIPPER_IDLE,
    GRIPPER_OPENING,
    GRIPPER_CLOSING
} GripperState_t;

typedef enum {
    GRIPPER_COMMAND_NONE,
    GRIPPER_COMMAND_OPEN,
    GRIPPER_COMMAND_CLOSE
} GripperCommand_t;

static const ProgramSettingOption_t gripper_part_options[] = {
    {"Without", 0}, {"With", 1}
};
static const ProgramSettingOption_t gripper_position_options[] = {
    {"Open", 1}, {"Closed", 0}
};
static const ProgramSettingOption_t gripper_time_options[] = {
    {"1s", 1}, {"2s", 2}, {"5s", 5}, {"10s", 10}, {"20s", 20}
};

const ProgramSettingDescriptor_t Gripper_Settings[GRIPPER_SETTING_COUNT] = {
    {"Start pos", gripper_position_options, 2, 0},
    {"Part", gripper_part_options, 2, 0},
    {"Open time", gripper_time_options, 5, 1},
    {"Close time", gripper_time_options, 5, 1}
};

static volatile uint8_t output_states[3];
static volatile GripperState_t gripper_state;
static GripperCommand_t pending_command;
static uint8_t previous_activate_input;
static uint8_t previous_deactivate_input;
static ProgramTimer_t movement_timer;
static uint32_t movement_duration_ms;

static void Gripper_SetOutputs(uint8_t output1, uint8_t output2,
                               uint8_t output3)
{
    output_states[0] = output1;
    output_states[1] = output2;
    output_states[2] = output3;
    PlcIo_WriteOutput(GRIPPER_OUTPUT_OPEN, output1);
    PlcIo_WriteOutput(GRIPPER_OUTPUT_CLOSED_WITH_PART, output2);
    PlcIo_WriteOutput(GRIPPER_OUTPUT_CLOSED_WITHOUT_PART, output3);
}

static void Gripper_SetPositionOutput(uint8_t is_open)
{
    if (is_open) {
        Gripper_SetOutputs(1, 0, 0);
    } else if (ProgramSettings_GetValue(
                   PROGRAM_GRIPPER, GRIPPER_SETTING_PART)) {
        Gripper_SetOutputs(0, 1, 0);
    } else {
        Gripper_SetOutputs(0, 0, 1);
    }
}

static void Gripper_ForceUnusedOutputsOff(void)
{
    for (uint8_t output = 4; output <= 8; output++) {
        PlcIo_WriteOutput(output, 0);
    }
}

void Gripper_Init(void)
{
    gripper_state = GRIPPER_IDLE;
    pending_command = GRIPPER_COMMAND_NONE;
    previous_activate_input = PlcIo_ReadInput(GRIPPER_INPUT_ACTIVATE);
    previous_deactivate_input = PlcIo_ReadInput(GRIPPER_INPUT_DEACTIVATE);

    Gripper_ForceUnusedOutputsOff();
    Gripper_SetPositionOutput((uint8_t)ProgramSettings_GetValue(
        PROGRAM_GRIPPER, GRIPPER_SETTING_START_POSITION));
    Menu_RequestRedraw();
}

void Gripper_Process(uint8_t button_events)
{
    if (Button_IsEmergencyActive()) {
        return;
    }

    const uint8_t activate_input =
        PlcIo_ReadInput(GRIPPER_INPUT_ACTIVATE);
    const uint8_t deactivate_input =
        PlcIo_ReadInput(GRIPPER_INPUT_DEACTIVATE);
    const uint8_t activate_edge =
        activate_input && !previous_activate_input;
    const uint8_t deactivate_edge =
        deactivate_input && !previous_deactivate_input;

    previous_activate_input = activate_input;
    previous_deactivate_input = deactivate_input;

    if (activate_edge != deactivate_edge) {
        pending_command = activate_edge
            ? GRIPPER_COMMAND_CLOSE
            : GRIPPER_COMMAND_OPEN;
    }
    if ((button_events & BUTTON_PROGRAM_USER_1) != 0U) {
        pending_command = GRIPPER_COMMAND_OPEN;
    } else if ((button_events & BUTTON_PROGRAM_USER_2) != 0U) {
        pending_command = GRIPPER_COMMAND_CLOSE;
    }

    Gripper_ForceUnusedOutputsOff();

    if (gripper_state != GRIPPER_IDLE) {
        const uint8_t is_opening = gripper_state == GRIPPER_OPENING;
        if (ProgramTimer_Expired(&movement_timer, movement_duration_ms)) {
            gripper_state = GRIPPER_IDLE;
            Gripper_SetPositionOutput(is_opening);
            Menu_RequestRedraw();
        }
        return;
    }

    if (pending_command == GRIPPER_COMMAND_NONE) {
        return;
    }

    const GripperCommand_t command = pending_command;
    pending_command = GRIPPER_COMMAND_NONE;

    if (command == GRIPPER_COMMAND_OPEN && !output_states[GRIPPER_OUTPUT_OPEN - 1]) {
        gripper_state = GRIPPER_OPENING;
        movement_duration_ms = (uint32_t)ProgramSettings_GetValue(
            PROGRAM_GRIPPER, GRIPPER_SETTING_OPEN_TIME) * 1000U;
    } else if (command == GRIPPER_COMMAND_CLOSE &&
               output_states[GRIPPER_OUTPUT_OPEN - 1]) {
        gripper_state = GRIPPER_CLOSING;
        movement_duration_ms = (uint32_t)ProgramSettings_GetValue(
            PROGRAM_GRIPPER, GRIPPER_SETTING_CLOSE_TIME) * 1000U;
    } else {
        return;
    }

    Gripper_SetOutputs(0, 0, 0);
    ProgramTimer_Start(&movement_timer);
    Menu_RequestRedraw();
}

void Gripper_Pause(void)
{
    ProgramTimer_Pause(&movement_timer);
    for (uint8_t output = GRIPPER_OUTPUT_OPEN;
         output <= GRIPPER_OUTPUT_CLOSED_WITHOUT_PART;
         output++) {
        PlcIo_WriteOutput(output, 0U);
    }
    Menu_RequestRedraw();
}

void Gripper_Resume(void)
{
    ProgramTimer_Resume(&movement_timer);

    if (gripper_state == GRIPPER_IDLE) {
        Gripper_SetPositionOutput(output_states[GRIPPER_OUTPUT_OPEN - 1]);
    }
    Menu_RequestRedraw();
}

uint8_t Gripper_GetOutput(uint8_t output_num)
{
    if (output_num < GRIPPER_OUTPUT_OPEN ||
        output_num > GRIPPER_OUTPUT_CLOSED_WITHOUT_PART) {
        return 0;
    }

    return output_states[output_num - 1];
}

const char *Gripper_GetStatus(void)
{
    if (Button_IsEmergencyActive()) {
        return "EMERGENCY STOP";
    }

    switch (gripper_state) {
        case GRIPPER_IDLE:
            return output_states[GRIPPER_OUTPUT_OPEN - 1]
                ? "Idle - open"
                : "Idle - closed";
        case GRIPPER_OPENING:
            return "Opening";
        case GRIPPER_CLOSING:
            return "Closing";
        default:
            Error_Handler();
            return "Error";
    }
}
