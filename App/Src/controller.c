/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    controller.c
  * @brief   Joystick navigation and settings editing.
  ******************************************************************************
  */
/* USER CODE END Header */

#include "controller.h"
#include "adc.h"
#include "button.h"
#include "menu.h"
#include "program_run.h"
#include "program_settings.h"
#include "programs.h"
#include "cmsis_os2.h"

#define JOYSTICK_LOW_THRESHOLD 500U
#define JOYSTICK_HIGH_THRESHOLD 3500U
#define JOYSTICK_CENTER_LOW 1500U
#define JOYSTICK_CENTER_HIGH 2500U
#define CONTROLLER_PROCESS_INTERVAL_MS 10U

typedef enum {
    JOYSTICK_NONE,
    JOYSTICK_UP,
    JOYSTICK_DOWN,
    JOYSTICK_LEFT,
    JOYSTICK_RIGHT
} JoystickDirection_t;

static uint16_t adc_buffer[2];
static uint8_t y_axis_locked;
static uint8_t x_axis_locked;
static uint8_t selected_setting;
static uint8_t setting_editing;
static uint8_t draft_option;
static MachineSettingsGroup_t machine_settings_group;

int item_selected = 0;
uint8_t active_screen = MENU_SCREEN_MENU;


/** Send the current navigation and editing state to the menu display. */
static void Controller_SendMenuUpdate(void)
{
    Menu_SendUpdate(active_screen, item_selected, selected_setting,setting_editing, draft_option, machine_settings_group);
}

/** Map a visible machine setting row to its underlying settings index. */
static uint8_t Controller_GetSettingIndex(void)
{
    if (item_selected == PROGRAM_MACHINE &&
        machine_settings_group != MACHINE_SETTINGS_GROUP_MAIN) {
        return MachineSettings_GetSettingIndex(machine_settings_group, selected_setting);
    }
    return selected_setting;
}


/** Convert one joystick axis reading into a direction with center re-arming. */
static JoystickDirection_t Controller_ReadAxisDirection(
    uint32_t value, uint8_t *axis_locked,
    JoystickDirection_t low_direction, JoystickDirection_t high_direction)
{
    // Require the stick to return to center before accepting another move.
    if (*axis_locked) {
        if (value > JOYSTICK_CENTER_LOW && value < JOYSTICK_CENTER_HIGH) {
            *axis_locked = 0;
        }
        return JOYSTICK_NONE;
    }

    if (value < JOYSTICK_LOW_THRESHOLD) {
        *axis_locked = 1;
        return low_direction;
    }
    if (value > JOYSTICK_HIGH_THRESHOLD) {
        *axis_locked = 1;
        return high_direction;
    }

    return JOYSTICK_NONE;
}

/** Move through menu items or settings using vertical joystick movement. */
static uint8_t Controller_HandleVerticalInput(JoystickDirection_t direction)
{
    // On the main screen, move between programs and wrap at either end.
    if (active_screen == MENU_SCREEN_MENU) {
        if (direction == JOYSTICK_UP) {
            item_selected = (item_selected + NUM_ITEMS - 1) % NUM_ITEMS;
        } else if (direction == JOYSTICK_DOWN) {
            item_selected = (item_selected + 1) % NUM_ITEMS;
        } else {
            // Ignore horizontal input on the program list.
            return 0;
        }

        // A new program selection starts at its first settings row.
        selected_setting = 0;
        setting_editing = 0;
        machine_settings_group = MACHINE_SETTINGS_GROUP_MAIN;
        return 1;
    }

    // Only move between settings when browsing, not while choosing an option.
    // Vertical input has no effect on screens other than the menu and settings.
    if (active_screen == MENU_SCREEN_SETTINGS && !setting_editing && (direction == JOYSTICK_UP || direction == JOYSTICK_DOWN)) {
        uint8_t setting_count;
        // Machine settings use either main-screen rows or the selected subgroup.
        if (item_selected == PROGRAM_MACHINE) {
            if (machine_settings_group == MACHINE_SETTINGS_GROUP_MAIN) {
                setting_count = MachineSettings_GetMainRowCount();
            } else {
                setting_count = MachineSettings_GetGroupSettingCount(machine_settings_group);
            }
        } else {
            setting_count = ProgramSettings_GetCount((ProgramId_t)item_selected);
        }

        // Do not navigate an empty settings list.
        if (setting_count == 0) {
            return 0;
        }

        // Update the selected row in the requested direction.
        // Wrap from the first row to the last and vice versa.
        if (direction == JOYSTICK_UP) {
            selected_setting = (selected_setting + setting_count - 1) % setting_count;
        } else {
            selected_setting = (selected_setting + 1) % setting_count;
        }
        return 1;
    }

    return 0;
}

/** Move the draft selection forward or backward through the current options. */
static uint8_t Controller_CycleDraftOption(uint8_t forward)
{
    const uint8_t option_count = ProgramSettings_GetOptionCount((ProgramId_t)item_selected, Controller_GetSettingIndex());

    if (option_count == 0) {
        return 0;
    }

    if (forward) {
        draft_option = (draft_option + 1) % option_count;
    } else {
        draft_option = (draft_option + option_count - 1) % option_count;
    }
    return 1;
}

/** Handle horizontal navigation, program start/stop, and option cycling. */
static uint8_t Controller_HandleHorizontalInput(JoystickDirection_t direction)
{
    if (direction == JOYSTICK_RIGHT) {
        if (active_screen == MENU_SCREEN_MENU) {
            // Enter the selected program's settings from the program list.
            active_screen = MENU_SCREEN_SETTINGS;
            selected_setting = 0;
            setting_editing = 0;
            machine_settings_group = MACHINE_SETTINGS_GROUP_MAIN;
            return 1;
        }

        if (active_screen == MENU_SCREEN_SETTINGS) {
            if (setting_editing) {
                // While editing, right cycles the draft instead of changing screens.
                return Controller_CycleDraftOption(1);
            }

            if (item_selected == PROGRAM_MACHINE && machine_settings_group != MACHINE_SETTINGS_GROUP_MAIN) {
                // Machine subgroups are opened explicitly from their main-menu row.
                return 0;
            }

            // Right starts the selected program and opens its item screen.
            active_screen = MENU_SCREEN_ITEM;
            ProgramRun_Start((ProgramId_t)item_selected);
            return 1;
        }
    } else if (direction == JOYSTICK_LEFT) {
        if (active_screen == MENU_SCREEN_SETTINGS) {
            if (setting_editing) {
                // Left cycles backward through the draft options while editing.
                return Controller_CycleDraftOption(0);
            }

            if (item_selected == PROGRAM_MACHINE && machine_settings_group != MACHINE_SETTINGS_GROUP_MAIN) {
                // Return to the parent row that opened the current machine settings group.
                const uint8_t parent_row = MachineSettings_GetMainRowForGroup(machine_settings_group);
                machine_settings_group = MACHINE_SETTINGS_GROUP_MAIN;
                selected_setting = parent_row;
                return 1;
            }

            // Leave settings and return to the program list.
            active_screen = MENU_SCREEN_MENU;
            return 1;
        }

        if (active_screen == MENU_SCREEN_ITEM) {
            // Suspend the active program, then clear its outputs before leaving.
            ProgramRun_Stop();  //This generally just suspends the task
            // Each emulation program has its own stop function aswell
            switch ((ProgramId_t)item_selected) {
                case PROGRAM_MACHINE:
                    Machine_Stop();
                    break;
                case PROGRAM_GRIPPER:
                    Gripper_Stop();
                    break;
                case PROGRAM_TEST_IO:
                    TestIo_Stop();
                    break;
                default:
                    Error_Handler();
                    break;
            }
            active_screen = MENU_SCREEN_SETTINGS;
            return 1;
        }
    }

    return 0;
}

/** Open settings or enter, edit, and commit a setting using the controller button. */
static uint8_t Controller_HandleButtonClick(void)
{
    if (active_screen == MENU_SCREEN_MENU) {
        active_screen = MENU_SCREEN_SETTINGS;
        selected_setting = 0;
        setting_editing = 0;
        machine_settings_group = MACHINE_SETTINGS_GROUP_MAIN;
        return 1;
    }

    if (active_screen != MENU_SCREEN_SETTINGS) {
        return 0;
    }

    if (item_selected == PROGRAM_MACHINE && machine_settings_group == MACHINE_SETTINGS_GROUP_MAIN && !setting_editing) {
        // The first two machine rows are direct options; later rows open subgroups.
        if (selected_setting < 2) {
            draft_option = ProgramSettings_GetOptionIndex(PROGRAM_MACHINE, selected_setting);
            setting_editing = 1;
            return 1;
        }

        const uint8_t group = MachineSettings_GetMainGroupAtRow(selected_setting);
        if (group >= MACHINE_SETTINGS_GROUP_DOOR &&
            group <= MACHINE_SETTINGS_GROUP_SIGNALS) {
            machine_settings_group = (MachineSettingsGroup_t)group;
            selected_setting = 0;
            setting_editing = 0;
            return 1;
        }
        return 0;
    }

    // A click commits the draft or starts editing from the saved option.
    if (setting_editing) {
        ProgramSettings_SetOptionIndex((ProgramId_t)item_selected,Controller_GetSettingIndex(),draft_option);
        setting_editing = 0;
    } else {
        draft_option = ProgramSettings_GetOptionIndex((ProgramId_t)item_selected, Controller_GetSettingIndex());
        setting_editing = 1;
    }
    return 1;
}

/** Initialize program settings, start joystick ADC sampling, and refresh the menu. */
void Controller_Init(void)
{

    ProgramSettings_Init();

    // ADC1 DMA continuously refreshes Y in slot 0 and X in slot 1.
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buffer, 2);

    Controller_SendMenuUpdate();
}

/** Read joystick and button events, update navigation, and refresh the menu as needed. */
void Controller_Process(void)
{
    const uint32_t raw_y = adc_buffer[0];
    const uint32_t raw_x = adc_buffer[1];
    const uint8_t controller_pressed = Button_TakeControllerPress();
    const JoystickDirection_t vertical_direction =   Controller_ReadAxisDirection(raw_y, &y_axis_locked,JOYSTICK_UP, JOYSTICK_DOWN);
    const JoystickDirection_t horizontal_direction = Controller_ReadAxisDirection(raw_x, &x_axis_locked,JOYSTICK_LEFT, JOYSTICK_RIGHT);
    uint8_t update_needed = 0;

    // Apply each input in order so the display is updated once after all changes.
    if (Controller_HandleVerticalInput(vertical_direction)) {
        update_needed = 1;
    }
    if (Controller_HandleHorizontalInput(horizontal_direction)) {
        update_needed = 1;
    }
    if (controller_pressed != 0U && Controller_HandleButtonClick()) {
        update_needed = 1;
    }

    if (update_needed) {
        Controller_SendMenuUpdate();
    }

    osDelay(CONTROLLER_PROCESS_INTERVAL_MS);
}
