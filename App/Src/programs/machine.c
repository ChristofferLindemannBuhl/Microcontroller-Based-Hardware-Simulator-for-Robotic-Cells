#include "programs.h"
#include "button.h"
#include "main.h"
#include "menu.h"
#include "plc_io.h"
#include "program_timer.h"

/* Values are the one-based PLC input channels used by PlcIo_ReadInput. */
typedef enum {
    MACHINE_INPUT_DOOR_OPEN_REQUEST = 1,
    MACHINE_INPUT_DOOR_CLOSE_REQUEST = 2,
    MACHINE_INPUT_WORKHOLD_OPEN_REQUEST = 3,
    MACHINE_INPUT_WORKHOLD_CLOSE_REQUEST = 4,
    MACHINE_INPUT_PROGRAM_BIT_1 = 5,
    MACHINE_INPUT_PROGRAM_BIT_2 = 6,
    MACHINE_INPUT_ALARM_RESET = 7,
    MACHINE_INPUT_PROGRAM_START = 8
} MachineInput_t;

/* Values are the one-based PLC output channels used by PlcIo_WriteOutput. */
typedef enum {
    MACHINE_OUTPUT_DOOR_OPEN = 1,
    MACHINE_OUTPUT_DOOR_CLOSED = 2,
    MACHINE_OUTPUT_WORKHOLD_OPEN = 3,
    MACHINE_OUTPUT_WORKHOLD_CLOSED = 4,
    MACHINE_OUTPUT_PROCESSING = 5,
    MACHINE_OUTPUT_NOT_PROCESSING = 6,
    MACHINE_OUTPUT_END = 7,
    MACHINE_OUTPUT_ALARM = 8
} MachineOutput_t;

#define MACHINE_COMMAND_PULSE_MS 100U

typedef enum {
    MACHINE_IDLE,
    MACHINE_START_DELAY,
    MACHINE_RUNNING,
    MACHINE_COMPLETE,
    MACHINE_ERROR
} MachineState_t;

typedef enum {
    MACHINE_ERROR_NONE,
    MACHINE_ERROR_DOOR_NOT_CLOSED,
    MACHINE_ERROR_WORKHOLD_NOT_CLOSED,
    MACHINE_ERROR_DOOR_OPEN_DURING_RUN,
    MACHINE_ERROR_WORKHOLD_OPEN_DURING_RUN
} MachineError_t;

typedef enum {
    MACHINE_SETTING_HAS_DOOR,
    MACHINE_SETTING_HAS_WORKHOLDING,
    MACHINE_SETTING_DOOR_CONTROL,
    MACHINE_SETTING_DOOR_FEEDBACK,
    MACHINE_SETTING_DOOR_TRAVEL,
    MACHINE_SETTING_DOOR_INITIAL,
    MACHINE_SETTING_WORKHOLD_CONTROL,
    MACHINE_SETTING_WORKHOLD_FEEDBACK,
    MACHINE_SETTING_WORKHOLD_TRAVEL,
    MACHINE_SETTING_WORKHOLD_INITIAL,
    MACHINE_SETTING_START_TRIGGER,
    MACHINE_SETTING_FINISH_DELAY,
    MACHINE_SETTING_PROCESS_STATE,
    MACHINE_SETTING_START_DELAY,
    MACHINE_SETTING_CYCLE_TIME,
    MACHINE_SETTING_CYCLE_BY_PROGRAM,
    MACHINE_SETTING_END_SIGNAL,
    MACHINE_SETTING_INPUT_POLARITY,
    MACHINE_SETTING_OUTPUT_POLARITY,
    MACHINE_SETTING_CYCLE_1_TIME,
    MACHINE_SETTING_CYCLE_2_TIME,
    MACHINE_SETTING_CYCLE_3_TIME
} MachineSettingIndex_t;

static const ProgramSettingOption_t machine_boolean_options[] = {
    {"Yes", 1}, {"No", 0}
};
static const ProgramSettingOption_t machine_control_options[] = {
    {"Static", 0}, {"Pulse", 1}
};
static const ProgramSettingOption_t machine_feedback_options[] = {
    {"Both", 0}, {"Open", 1}, {"Closed", 2}, {"None", 3}
};
static const ProgramSettingOption_t machine_travel_options[] = {
    {"0s", 0}, {"1s", 1}, {"2s", 2}, {"5s", 5},
    {"10s", 10}, {"30s", 30}, {"60s", 60}
};
static const ProgramSettingOption_t machine_position_options[] = {
    {"Open", 1}, {"Closed", 0}
};
static const ProgramSettingOption_t machine_process_options[] = {
    {"Proc", 0}, {"Not proc", 1}, {"Both", 2}
};
static const ProgramSettingOption_t machine_start_trigger_options[] = {
    {"Signal", 0}, {"Program", 1}
};
static const ProgramSettingOption_t machine_finish_delay_options[] = {
    {"1s", 1}, {"2s", 2}, {"5s", 5}, {"10s", 10}, {"20s", 20}
};
static const ProgramSettingOption_t machine_start_delay_options[] = {
    {"0s", 0}, {"0.5s", 500}, {"1s", 1000}, {"5s", 5000},
    {"30s", 30000}
};
static const ProgramSettingOption_t machine_cycle_options[] = {
    {"1s", 1}, {"5s", 5}, {"15s", 15}, {"1m", 60},
    {"5m", 300}, {"1h", 3600}
};
static const ProgramSettingOption_t machine_optional_cycle_options[] = {
    {"Default", 0}, {"1s", 1}, {"5s", 5}, {"15s", 15},
    {"1m", 60}, {"5m", 300}, {"1h", 3600}
};
static const ProgramSettingOption_t machine_end_options[] = {
    {"Static", 0}, {"Pulse", 1}, {"None", 2}
};
static const ProgramSettingOption_t machine_polarity_options[] = {
    {"High", 0}, {"Low", 1}
};
const ProgramSettingDescriptor_t Machine_Settings[MACHINE_SETTING_COUNT] = {
    {"Has door", machine_boolean_options, 2, 0},
    {"Has workholding", machine_boolean_options, 2, 0},
    {"Door ctrl", machine_control_options, 2, 0},
    {"Door fb", machine_feedback_options, 4, 0},
    {"Door time", machine_travel_options, 7, 2},
    {"Door init", machine_position_options, 2, 1},
    {"Hold ctrl", machine_control_options, 2, 0},
    {"Hold fb", machine_feedback_options, 4, 0},
    {"Hold time", machine_travel_options, 7, 1},
    {"Hold init", machine_position_options, 2, 1},
    {"Start mode", machine_start_trigger_options, 2, 1},
    {"Finish wait", machine_finish_delay_options, 5, 1},
    {"Proc state", machine_process_options, 3, 2},
    {"Delay", machine_start_delay_options, 5, 1},
    {"Cycle time", machine_cycle_options, 6, 2},
    {"Cycle/pgm", machine_boolean_options, 2, 1},
    {"End signal", machine_end_options, 3, 1},
    {"In level", machine_polarity_options, 2, 0},
    {"Out level", machine_polarity_options, 2, 0},
    {"Prog1 time", machine_optional_cycle_options, 7, 0},
    {"Prog2 time", machine_optional_cycle_options, 7, 0},
    {"Prog3 time", machine_optional_cycle_options, 7, 0}
};

static volatile MachineState_t machine_state;
static MachineError_t machine_error;
static uint8_t start_armed;
static uint8_t selected_program_code;
static uint8_t previous_display_program_code;
static uint8_t door_position_open;
static uint8_t door_moving;
static uint8_t door_target_open;
static uint8_t door_state_pulse_active;
static uint8_t workhold_position_open;
static uint8_t workhold_moving;
static uint8_t workhold_target_open;
static uint8_t workhold_state_pulse_active;
static uint8_t end_pulse_active;
static ProgramTimer_t machine_timer;
static ProgramTimer_t door_travel_timer;
static ProgramTimer_t door_state_pulse_timer;
static ProgramTimer_t workhold_travel_timer;
static ProgramTimer_t workhold_state_pulse_timer;
static ProgramTimer_t end_pulse_timer;

static const MachineOutput_t machine_outputs[] = {
    MACHINE_OUTPUT_DOOR_OPEN,
    MACHINE_OUTPUT_DOOR_CLOSED,
    MACHINE_OUTPUT_WORKHOLD_OPEN,
    MACHINE_OUTPUT_WORKHOLD_CLOSED,
    MACHINE_OUTPUT_PROCESSING,
    MACHINE_OUTPUT_NOT_PROCESSING,
    MACHINE_OUTPUT_END,
    MACHINE_OUTPUT_ALARM
};

/* Returns the configured value for a Machine setting. */
static int32_t Machine_GetSetting(uint8_t setting)
{
    return ProgramSettings_GetValue(PROGRAM_MACHINE, setting);
}

/* Counts the visible rows in the Machine settings overview. */
uint8_t MachineSettings_GetMainRowCount(void)
{
    return (uint8_t)(2 + (Machine_GetSetting(MACHINE_SETTING_HAS_DOOR) != 0) + (Machine_GetSetting(MACHINE_SETTING_HAS_WORKHOLDING) != 0) + 2);
}

/* Maps a Machine overview row to its settings group, or UINT8_MAX for settings. */
uint8_t MachineSettings_GetMainGroupAtRow(uint8_t row)
{
    uint8_t group_row = 2;

    if (row < 2) {
        return UINT8_MAX;
    }
    if (Machine_GetSetting(MACHINE_SETTING_HAS_DOOR) != 0) {
        if (row == group_row) {
            return MACHINE_SETTINGS_GROUP_DOOR;
        }
        group_row++;
    }
    if (Machine_GetSetting(MACHINE_SETTING_HAS_WORKHOLDING) != 0) {
        if (row == group_row) {
            return MACHINE_SETTINGS_GROUP_WORKHOLDING;
        }
        group_row++;
    }
    if (row == group_row) {
        return MACHINE_SETTINGS_GROUP_PROGRAMS;
    }
    if (row == group_row + 1) {
        return MACHINE_SETTINGS_GROUP_SIGNALS;
    }
    return UINT8_MAX;
}

/* Finds the overview row for a group that is currently visible. */
uint8_t MachineSettings_GetMainRowForGroup(MachineSettingsGroup_t group)
{
    const uint8_t row_count = MachineSettings_GetMainRowCount();

    for (uint8_t row = 2; row < row_count; row++) {
        if (MachineSettings_GetMainGroupAtRow(row) == (uint8_t)group) {
            return row;
        }
    }
    Error_Handler();
    return 0;
}

/* Returns how many settings are available in a Machine settings group. */
uint8_t MachineSettings_GetGroupSettingCount(MachineSettingsGroup_t group)
{
    switch (group) {
        case MACHINE_SETTINGS_GROUP_DOOR:
            return 4;
        case MACHINE_SETTINGS_GROUP_WORKHOLDING:
            return 4;
        case MACHINE_SETTINGS_GROUP_PROGRAMS:
            return (uint8_t)(9 + (Machine_GetSetting(MACHINE_SETTING_START_TRIGGER) != 0));
        case MACHINE_SETTINGS_GROUP_SIGNALS:
            return 2;
        case MACHINE_SETTINGS_GROUP_MAIN:
        default:
            Error_Handler();
            return 0;
    }
}

/* Maps a row within a Machine settings group to its setting index. */
uint8_t MachineSettings_GetSettingIndex(MachineSettingsGroup_t group, uint8_t row)
{
    static const uint8_t program_setting_indices[] = {
        MACHINE_SETTING_START_TRIGGER,
        MACHINE_SETTING_FINISH_DELAY,
        MACHINE_SETTING_PROCESS_STATE,
        MACHINE_SETTING_START_DELAY,
        MACHINE_SETTING_CYCLE_TIME,
        MACHINE_SETTING_CYCLE_BY_PROGRAM,
        MACHINE_SETTING_END_SIGNAL,
        MACHINE_SETTING_CYCLE_1_TIME,
        MACHINE_SETTING_CYCLE_2_TIME,
        MACHINE_SETTING_CYCLE_3_TIME
    };
    uint8_t count;

    if (group == MACHINE_SETTINGS_GROUP_MAIN) {
        Error_Handler();
        return 0;
    }
    count = MachineSettings_GetGroupSettingCount(group);
    if (row >= count) {
        Error_Handler();
        return 0;
    }

    switch (group) {
        case MACHINE_SETTINGS_GROUP_DOOR:
            return (uint8_t)(MACHINE_SETTING_DOOR_CONTROL + row);
        case MACHINE_SETTINGS_GROUP_WORKHOLDING:
            return (uint8_t)(MACHINE_SETTING_WORKHOLD_CONTROL + row);
        case MACHINE_SETTINGS_GROUP_PROGRAMS:
            if (Machine_GetSetting(MACHINE_SETTING_START_TRIGGER) != 0 || row == 0) {
                return program_setting_indices[row];
            }
            return program_setting_indices[row + 1];
        case MACHINE_SETTINGS_GROUP_SIGNALS:
            return (uint8_t)(MACHINE_SETTING_INPUT_POLARITY + row);
        case MACHINE_SETTINGS_GROUP_MAIN:
        default:
            Error_Handler();
            return 0;
    }
}

/* Returns the display name for a Machine settings group. */
const char *MachineSettings_GetGroupName(MachineSettingsGroup_t group)
{
    switch (group) {
        case MACHINE_SETTINGS_GROUP_DOOR:
            return "Door";
        case MACHINE_SETTINGS_GROUP_WORKHOLDING:
            return "Workholding";
        case MACHINE_SETTINGS_GROUP_PROGRAMS:
            return "Programs";
        case MACHINE_SETTINGS_GROUP_SIGNALS:
            return "Signals";
        case MACHINE_SETTINGS_GROUP_MAIN:
        default:
            Error_Handler();
            return "";
    }
}

/* Reads a Machine PLC input and applies the configured input polarity. */
static uint8_t Machine_ReadInput(MachineInput_t input)
{
    uint8_t active = PlcIo_ReadInput((uint8_t)input);

    if (Machine_GetSetting(MACHINE_SETTING_INPUT_POLARITY) != 0) {
        active = !active;
    }
    return active;
}

/* Writes a Machine PLC output with the configured output polarity. */
static void Machine_WriteOutput(MachineOutput_t output, uint8_t active)
{
    if (output != MACHINE_OUTPUT_ALARM &&
        Machine_GetSetting(MACHINE_SETTING_OUTPUT_POLARITY) != 0) {
        active = !active;
    }
    PlcIo_WriteOutput((uint8_t)output, active);
}

/* Writes the E-stop alarm output, which is always active-high. */
static void Machine_WriteAlarmOutput(uint8_t active)
{
    PlcIo_WriteOutput((uint8_t)MACHINE_OUTPUT_ALARM, active);
}

/* Clears every PLC output assigned to the Machine program. */
static void Machine_ClearOutputs(void)
{
    for (uint8_t index = 0; index < sizeof(machine_outputs) / sizeof(machine_outputs[0]); index++) {
        Machine_WriteOutput(machine_outputs[index], 0);
    }
}

/* Clears machine outputs except a latched alarm. */
static void Machine_ClearOutputsExceptAlarm(void)
{
    for (uint8_t index = 0; index < sizeof(machine_outputs) / sizeof(machine_outputs[0]); index++) {
        if (machine_outputs[index] != MACHINE_OUTPUT_ALARM) {
            Machine_WriteOutput(machine_outputs[index], 0);
        }
    }
}

/* Changes the machine state and requests a screen refresh when it changes. */
static void Machine_SetState(MachineState_t state)
{
    if (machine_state != state) {
        machine_state = state;
        Menu_RequestRedraw();
    }
}

/* Stores the error cause and enters the latched error state. */
static void Machine_SetError(MachineError_t error)
{
    if (machine_error != error && machine_state == MACHINE_ERROR) {
        Menu_RequestRedraw();
    }
    machine_error = error;
    Machine_SetState(MACHINE_ERROR);
}

/* Clears motion/process outputs and keeps the alarm output active. */
static void Machine_ApplyErrorOutputs(void)
{
    Machine_ClearOutputsExceptAlarm();
    Machine_WriteOutput(MACHINE_OUTPUT_PROCESSING, 0);
    Machine_WriteOutput(MACHINE_OUTPUT_NOT_PROCESSING,Machine_GetSetting(MACHINE_SETTING_PROCESS_STATE) != 0);
    Machine_WriteOutput(MACHINE_OUTPUT_END, 0);
    Machine_WriteAlarmOutput(1);
}

/*
 * Returns whether the feedback setting permits reporting this position:
 * 0 reports both positions, 1 only open, 2 only closed, and 3 neither.
 * This filters the simulated state outputs
 */
static uint8_t Machine_FeedbackCheck(uint8_t feedback, uint8_t open)
{
    return feedback == 0 || (open && feedback == 1) || (!open && feedback == 2);
}

/* Updates one door/workholding device from requests, timing, and settings. */
static void Machine_UpdateDevice(uint8_t enabled, uint8_t *position_open,
                                 uint8_t *moving, uint8_t *target_open,
                                 uint8_t request_open, uint8_t request_close,
                                 uint8_t allow_open,
                                 uint8_t feedback, uint8_t travel_seconds,
                                 uint8_t control, MachineOutput_t open_output,
                                 MachineOutput_t closed_output,
                                 uint8_t *state_pulse_active,
                                 ProgramTimer_t *travel_timer,
                                 ProgramTimer_t *state_pulse_timer)
{
    if (!enabled) {
        *moving = 0;
        *state_pulse_active = 0;
        Machine_WriteOutput(open_output, 0);
        Machine_WriteOutput(closed_output, 0);
        return;
    }

    if (request_open != request_close && (!request_open || allow_open)) {
        const uint8_t requested_position = request_open;
        if (requested_position != *target_open || (!*moving && requested_position != *position_open)) {
            *target_open = requested_position;
            *moving = requested_position != *position_open;
            Menu_RequestRedraw();
            if (*moving) {
                ProgramTimer_Start(travel_timer);
            }
        }
    }

    if (*moving && ProgramTimer_Expired(travel_timer,(uint32_t)travel_seconds * 1000U)) {
        *position_open = *target_open;
        *moving = 0;
        *state_pulse_active = 1;
        ProgramTimer_Start(state_pulse_timer);
        Menu_RequestRedraw();
    }

    if (*state_pulse_active &&
        ProgramTimer_Expired(state_pulse_timer, MACHINE_COMMAND_PULSE_MS)) {
        *state_pulse_active = 0;
    }

    const uint8_t show_open = Machine_FeedbackCheck(feedback, 1) && *position_open && (control == 0 || *state_pulse_active);
    const uint8_t show_closed = Machine_FeedbackCheck(feedback, 0) && !*position_open && (control == 0 || *state_pulse_active);
    Machine_WriteOutput(open_output, show_open);
    Machine_WriteOutput(closed_output, show_closed);
}

/* Reads equipment requests and updates the configured door and workholding. */
static void Machine_UpdateEquipment(uint8_t button_events)
{
    const uint8_t process_running = machine_state == MACHINE_RUNNING;
    const uint8_t door_open_request =      Machine_ReadInput(MACHINE_INPUT_DOOR_OPEN_REQUEST)      || (!process_running && (button_events & BUTTON_PROGRAM_USER_4) != 0U);
    const uint8_t door_close_request =     Machine_ReadInput(MACHINE_INPUT_DOOR_CLOSE_REQUEST)     || (!process_running && (button_events & BUTTON_PROGRAM_USER_3) != 0U);
    const uint8_t workhold_open_request =  Machine_ReadInput(MACHINE_INPUT_WORKHOLD_OPEN_REQUEST)  || (!process_running && (button_events & BUTTON_PROGRAM_USER_1) != 0U);
    const uint8_t workhold_close_request = Machine_ReadInput(MACHINE_INPUT_WORKHOLD_CLOSE_REQUEST) || (!process_running && (button_events & BUTTON_PROGRAM_USER_2) != 0U);

    // Updates the settings for the door.
    Machine_UpdateDevice(
        (uint8_t)Machine_GetSetting(MACHINE_SETTING_HAS_DOOR),
        &door_position_open, &door_moving, &door_target_open,
        door_open_request, door_close_request, !process_running,
        (uint8_t)Machine_GetSetting(MACHINE_SETTING_DOOR_FEEDBACK),
        (uint8_t)Machine_GetSetting(MACHINE_SETTING_DOOR_TRAVEL),
        (uint8_t)Machine_GetSetting(MACHINE_SETTING_DOOR_CONTROL),
        MACHINE_OUTPUT_DOOR_OPEN, MACHINE_OUTPUT_DOOR_CLOSED,
        &door_state_pulse_active, &door_travel_timer,
        &door_state_pulse_timer);
    // Updates the settings for the workhold.
    Machine_UpdateDevice(
        (uint8_t)Machine_GetSetting(MACHINE_SETTING_HAS_WORKHOLDING),
        &workhold_position_open, &workhold_moving, &workhold_target_open,
        workhold_open_request, workhold_close_request, !process_running,
        (uint8_t)Machine_GetSetting(MACHINE_SETTING_WORKHOLD_FEEDBACK),
        (uint8_t)Machine_GetSetting(MACHINE_SETTING_WORKHOLD_TRAVEL),
        (uint8_t)Machine_GetSetting(MACHINE_SETTING_WORKHOLD_CONTROL),
        MACHINE_OUTPUT_WORKHOLD_OPEN, MACHINE_OUTPUT_WORKHOLD_CLOSED,
        &workhold_state_pulse_active, &workhold_travel_timer,
        &workhold_state_pulse_timer);
}

/* Reads the two program-selection bits and returns their combined code. */
uint8_t Machine_GetProgramCode(void)
{
    // Returns 0, 1, 2 or 3.
    return (uint8_t)(Machine_ReadInput(MACHINE_INPUT_PROGRAM_BIT_1) | (Machine_ReadInput(MACHINE_INPUT_PROGRAM_BIT_2) << 1));
}

/* Keeps the accepted program visible until the machine returns to idle. */
uint8_t Machine_GetDisplayedProgramCode(void)
{
    if (machine_state != MACHINE_IDLE && selected_program_code != 0) {
        return selected_program_code;
    }
    return Machine_GetProgramCode();
}

/* Returns whether the configured start condition is currently active. */
static uint8_t Machine_IsStartRequested(uint8_t program_code)
{
    if (program_code == 0) {
        return 0;
    }
    if (Machine_GetSetting(MACHINE_SETTING_START_TRIGGER) != 0) {
        return 1;
    }
    return Machine_ReadInput(MACHINE_INPUT_PROGRAM_START);
}

/* Returns the interlock error preventing a start, or NONE when ready. */
static MachineError_t Machine_GetStartError(void)
{
    if (Machine_GetSetting(MACHINE_SETTING_HAS_DOOR) && (door_position_open || door_moving)) {
        return MACHINE_ERROR_DOOR_NOT_CLOSED;
    }
    if (Machine_GetSetting(MACHINE_SETTING_HAS_WORKHOLDING) && (workhold_position_open || workhold_moving)) {
        return MACHINE_ERROR_WORKHOLD_NOT_CLOSED;
    }
    return MACHINE_ERROR_NONE;
}

/* Detects equipment that is open or moving while the process is running. */
static MachineError_t Machine_GetRunningInterlockError(void)
{
    if (Machine_GetSetting(MACHINE_SETTING_HAS_DOOR) && (door_position_open || door_moving || Machine_ReadInput(MACHINE_INPUT_DOOR_OPEN_REQUEST))) {
        return MACHINE_ERROR_DOOR_OPEN_DURING_RUN;
    }
    if (Machine_GetSetting(MACHINE_SETTING_HAS_WORKHOLDING) && (workhold_position_open || workhold_moving || Machine_ReadInput(MACHINE_INPUT_WORKHOLD_OPEN_REQUEST))) {
        return MACHINE_ERROR_WORKHOLD_OPEN_DURING_RUN;
    }
    return MACHINE_ERROR_NONE;
}

/* Selects the cycle duration, using a per-program override when configured. */
static uint32_t Machine_GetCycleTimeMs(void)
{
    int32_t cycle_seconds = Machine_GetSetting(MACHINE_SETTING_CYCLE_TIME);

    if (Machine_GetSetting(MACHINE_SETTING_CYCLE_BY_PROGRAM) != 0 && selected_program_code <= 3) {
        const int32_t override = Machine_GetSetting((uint8_t)(MACHINE_SETTING_CYCLE_1_TIME + selected_program_code - 1));
        if (override != 0) {
            cycle_seconds = override;
        }
    }
    return (uint32_t)cycle_seconds * 1000U;
}

/* Initializes Machine state, outputs, and the item-screen display. */
void Machine_Init(void)
{
    machine_state = MACHINE_IDLE;
    machine_error = MACHINE_ERROR_NONE;
    start_armed = 1;
    selected_program_code = 0;
    previous_display_program_code = Machine_GetProgramCode();
    door_position_open = (uint8_t)Machine_GetSetting(MACHINE_SETTING_DOOR_INITIAL);
    door_target_open = door_position_open;
    door_moving = 0;
    door_state_pulse_active = 0;
    workhold_position_open = (uint8_t)Machine_GetSetting(MACHINE_SETTING_WORKHOLD_INITIAL);
    workhold_target_open = workhold_position_open;
    workhold_moving = 0;
    workhold_state_pulse_active = 0;
    end_pulse_active = 0;
    Machine_ClearOutputs();
    Menu_RequestRedraw();
}

/* Advances equipment, start-delay, processing, and completion logic. */
void Machine_Process(uint8_t button_events)
{
    // Freeze machine processing while the emergency stop is active.
    if (Button_IsEmergencyActive()) {
        return;
    }

    // Read the current program and whether its configured start condition is active.
    const uint8_t program_code = Machine_GetProgramCode();
    const uint8_t start_requested = Machine_IsStartRequested(program_code);

    // Equipment controls remain available outside the latched error state.
    if (machine_state != MACHINE_ERROR) {
        Machine_WriteAlarmOutput(0);
        Machine_UpdateEquipment(button_events);

        // Refresh the display when the selected program changes.
        if (program_code != previous_display_program_code) {
            previous_display_program_code = program_code;
            Menu_RequestRedraw();
        }

    }

    switch (machine_state) {
        case MACHINE_ERROR: {
            // Keep error outputs active until the reset input is pressed.
            const uint8_t reset_input = Machine_ReadInput(MACHINE_INPUT_ALARM_RESET);
            if (reset_input) {
                start_armed = 0;
                door_moving = 0;
                workhold_moving = 0;
                door_state_pulse_active = 0;
                workhold_state_pulse_active = 0;
                machine_error = MACHINE_ERROR_NONE;
                Machine_SetState(MACHINE_IDLE);
                Machine_WriteAlarmOutput(0);
            } else {
                Machine_ApplyErrorOutputs();
                return;
            }
            break;
        }

        case MACHINE_IDLE:
            // Re-arm only after the start request is released, preventing retriggering.
            if (!start_requested) {
                start_armed = 1;
            } else if (start_armed) {
                start_armed = 0;
                selected_program_code = program_code;
                // Validate start conditions before beginning the start delay.
                const MachineError_t start_error = Machine_GetStartError();
                if (start_error == MACHINE_ERROR_NONE) {
                    end_pulse_active = 0;
                    ProgramTimer_Start(&machine_timer);
                    Machine_SetState(MACHINE_START_DELAY);
                } else {
                    Machine_SetError(start_error);
                    Machine_ApplyErrorOutputs();
                    return;
                }
            }
            break;

        case MACHINE_START_DELAY:
            // Recheck start conditions after the delay before entering the run state.
            if (ProgramTimer_Expired(&machine_timer,(uint32_t)Machine_GetSetting(MACHINE_SETTING_START_DELAY))) {
                const MachineError_t start_error = Machine_GetStartError();
                if (start_error == MACHINE_ERROR_NONE) {
                    ProgramTimer_Start(&machine_timer);
                    Machine_SetState(MACHINE_RUNNING);
                } else {
                    Machine_SetError(start_error);
                    Machine_ApplyErrorOutputs();
                    return;
                }
            }
            break;

        case MACHINE_RUNNING:
            // Stop the cycle immediately if a required running interlock fails.
            {
                const MachineError_t interlock_error = Machine_GetRunningInterlockError();
                if (interlock_error != MACHINE_ERROR_NONE) {
                    Machine_SetError(interlock_error);
                    end_pulse_active = 0;
                    Machine_ApplyErrorOutputs();
                    return;
                }
            }
            // End the cycle when its configured run time has elapsed.
            if (ProgramTimer_Expired(&machine_timer,Machine_GetCycleTimeMs())) {
                end_pulse_active = 1;
                ProgramTimer_Start(&end_pulse_timer);
                ProgramTimer_Start(&machine_timer);
                Machine_SetState(MACHINE_COMPLETE);
            }
            break;

        case MACHINE_COMPLETE:
            // Return to idle according to the selected start-trigger mode.
            if (Machine_GetSetting(MACHINE_SETTING_START_TRIGGER) != 0) {
                const uint32_t finish_delay_ms =
                    (uint32_t)Machine_GetSetting(MACHINE_SETTING_FINISH_DELAY) * 1000U;
                if (ProgramTimer_Expired(&machine_timer, finish_delay_ms)) {
                    if (Machine_GetSetting(MACHINE_SETTING_END_SIGNAL) != 1) {
                        end_pulse_active = 0;
                    }
                    Machine_SetState(MACHINE_IDLE);
                }
            } else if (!start_requested) {
                if (Machine_GetSetting(MACHINE_SETTING_END_SIGNAL) != 1) {
                    end_pulse_active = 0;
                }
                Machine_SetState(MACHINE_IDLE);
            }
            break;

        default:
            break;
    }

    // Clear a pulsed end signal after its configured pulse duration.
    if (end_pulse_active &&
        Machine_GetSetting(MACHINE_SETTING_END_SIGNAL) == 1 &&
        ProgramTimer_Expired(&end_pulse_timer, MACHINE_COMMAND_PULSE_MS)) {
        end_pulse_active = 0;
    }

    // Derive the processing outputs from the configured signal mode and run state.
    const int32_t process_state = Machine_GetSetting(MACHINE_SETTING_PROCESS_STATE);
    const uint8_t running = machine_state == MACHINE_RUNNING;
    const uint8_t processing_signal = process_state != 1 && running;
    const uint8_t not_processing_signal = (process_state == 1 || process_state == 2) && !running;
    Machine_WriteOutput(MACHINE_OUTPUT_PROCESSING, processing_signal);
    Machine_WriteOutput(MACHINE_OUTPUT_NOT_PROCESSING, not_processing_signal);

    // The end output can indicate the complete state, a timed pulse, or stay off.
    const int32_t end_signal = Machine_GetSetting(MACHINE_SETTING_END_SIGNAL);
    if (end_signal == 0) {
        Machine_WriteOutput(MACHINE_OUTPUT_END,machine_state == MACHINE_COMPLETE);
    } else if (end_signal == 1) {
        Machine_WriteOutput(MACHINE_OUTPUT_END, end_pulse_active);
    } else {
        Machine_WriteOutput(MACHINE_OUTPUT_END, 0);
    }

}

void Machine_Pause(void)
{
    ProgramTimer_Pause(&machine_timer);
    ProgramTimer_Pause(&door_travel_timer);
    ProgramTimer_Pause(&door_state_pulse_timer);
    ProgramTimer_Pause(&workhold_travel_timer);
    ProgramTimer_Pause(&workhold_state_pulse_timer);
    ProgramTimer_Pause(&end_pulse_timer);

    for (uint8_t output = MACHINE_OUTPUT_DOOR_OPEN;
         output <= MACHINE_OUTPUT_ALARM;
         output++) {
        PlcIo_WriteOutput(output, 0U);
    }
    Menu_RequestRedraw();
}

void Machine_Resume(void)
{
    ProgramTimer_Resume(&machine_timer);
    ProgramTimer_Resume(&door_travel_timer);
    ProgramTimer_Resume(&door_state_pulse_timer);
    ProgramTimer_Resume(&workhold_travel_timer);
    ProgramTimer_Resume(&workhold_state_pulse_timer);
    ProgramTimer_Resume(&end_pulse_timer);
    Menu_RequestRedraw();
}

/* Stops machine outputs and motion unless a Machine error is latched. */
void Machine_Stop(void)
{
    if (machine_state == MACHINE_ERROR) {
        return;
    }

    Machine_ClearOutputs();
    door_moving = 0;
    workhold_moving = 0;
    end_pulse_active = 0;
    start_armed = 0;
    machine_state = MACHINE_IDLE;
}

uint8_t Machine_IsRunning(void)
{
    return machine_state == MACHINE_RUNNING && !Button_IsEmergencyActive();
}

/* Returns a short text description of the current Machine state. */
const char *Machine_GetStatus(void)
{
    if (Button_IsEmergencyActive()) {
        return "EMERGENCY STOP";
    }

    switch (machine_state) {
        case MACHINE_IDLE:
            return "Idle";
        case MACHINE_START_DELAY:
            return "Starting";
        case MACHINE_RUNNING:
            return "Processing";
        case MACHINE_COMPLETE:
            return "Finished";
        case MACHINE_ERROR:
            switch (machine_error) {
                case MACHINE_ERROR_DOOR_NOT_CLOSED:
                    return "E: Door not closed";
                case MACHINE_ERROR_WORKHOLD_NOT_CLOSED:
                    return "E: Hold not closed";
                case MACHINE_ERROR_DOOR_OPEN_DURING_RUN:
                    return "E: Door opened";
                case MACHINE_ERROR_WORKHOLD_OPEN_DURING_RUN:
                    return "E: Hold opened";
                case MACHINE_ERROR_NONE:
                default:
                    return "Machine error";
            }
        default:
            return "Error";
    }
}

/* Returns the configured door's current state, or Disabled when absent. */
const char *Machine_GetDoorStatus(void)
{
    if (!Machine_GetSetting(MACHINE_SETTING_HAS_DOOR)) {
        return "Disabled";
    }
    if (door_moving) {
        return door_target_open ? "Opening" : "Closing";
    }
    return door_position_open ? "Open" : "Closed";
}

/* Returns the workholding station's current state, or Disabled when absent. */
const char *Machine_GetWorkholdingStatus(void)
{
    if (!Machine_GetSetting(MACHINE_SETTING_HAS_WORKHOLDING)) {
        return "Disabled";
    }
    if (workhold_moving) {
        return workhold_target_open ? "Opening" : "Closing";
    }
    return workhold_position_open ? "Open" : "Closed";
}
