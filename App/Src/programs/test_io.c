#include "programs.h"
#include "button.h"
#include "menu.h"
#include "plc_io.h"
#include "program_settings.h"

static const ProgramSettingOption_t test_io_boolean_options[] = {
    {"OFF", 0}, {"ON", 1}
};

const ProgramSettingDescriptor_t TestIo_Settings[IO_TEST_SETTING_COUNT] = {
    {"Output 1", test_io_boolean_options, 2, 0},
    {"Output 2", test_io_boolean_options, 2, 0},
    {"Output 3", test_io_boolean_options, 2, 0},
    {"Output 4", test_io_boolean_options, 2, 0},
    {"Output 5", test_io_boolean_options, 2, 0},
    {"Output 6", test_io_boolean_options, 2, 0},
    {"Output 7", test_io_boolean_options, 2, 0},
    {"Output 8", test_io_boolean_options, 2, 0}
};

static volatile uint8_t output_states[8];
static volatile uint8_t input_states[8];

/** Read the current inputs and apply all configured output states. */
void TestIo_Init(void)
{
    // The arrays are zero-based, while PLC channels are numbered from one.
    for (uint8_t i = 0; i < 8; i++) {
        input_states[i] = PlcIo_ReadInput(i + 1);
        output_states[i] =
            (uint8_t)ProgramSettings_GetValue(PROGRAM_TEST_IO, i);
        PlcIo_WriteOutput(i + 1, output_states[i]);
    }
    Menu_RequestRedraw();
}

/** Refresh input states and apply any output-setting changes. */
void TestIo_Process(void)
{
    // Do not change test outputs while the emergency stop is active.
    if (Button_IsEmergencyActive()) {
        return;
    }

    uint8_t input_changed = 0;
    uint8_t output_changed = 0;

    // Sample all inputs and remember whether the displayed input state changed.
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

    // Keep outputs aligned with their individual settings.
    for (uint8_t i = 0; i < 8; i++) {
        const uint8_t configured_output_state =
            (uint8_t)ProgramSettings_GetValue(PROGRAM_TEST_IO, i);
        if (configured_output_state != output_states[i]) {
            output_states[i] = configured_output_state;
            PlcIo_WriteOutput(i + 1, output_states[i]);
            output_changed = 1;
        }
    }

    // Refresh the display when an input or output state changed.
    if (input_changed || output_changed) {
        Menu_RequestRedraw();
    }
}

/** Turn off every test output when leaving the program. */
void TestIo_Stop(void)
{
    for (uint8_t output = 0; output < 8; output++) {
        output_states[output] = 0U;
        PlcIo_WriteOutput(output + 1U, 0U);
    }
}

/** Turn all test outputs off while preserving their configured states. */
void TestIo_Pause(void)
{
    for (uint8_t output = 0; output < 8; output++) {
        PlcIo_WriteOutput(output + 1U, 0U);
    }
    Menu_RequestRedraw();
}

/** Restore each test output to its configured state after a pause. */
void TestIo_Resume(void)
{
    for (uint8_t output = 0; output < 8; output++) {
        PlcIo_WriteOutput(output + 1U, output_states[output]);
    }
    Menu_RequestRedraw();
}

/** Return a test output's logical state, or OFF for an invalid channel. */
uint8_t TestIo_GetOutput(uint8_t output_num)
{
    if (output_num < 1 || output_num > 8) {
        return 0;
    }

    return output_states[output_num - 1];
}

/** Return the last sampled input state, or OFF for an invalid channel. */
uint8_t TestIo_GetInput(uint8_t input_num)
{
    if (input_num < 1 || input_num > 8) {
        return 0;
    }

    return input_states[input_num - 1];
}
