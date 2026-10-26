/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    controller.c
  * @brief   Joystick navigation, settings editing, and button input handling.
  ******************************************************************************
  */
/* USER CODE END Header */

#include "controller.h"
#include "adc.h"
#include "menu.h"
#include "program_run.h"
#include "program_settings.h"
#include "programs.h"
#include "cmsis_os2.h"

#define JOYSTICK_LOW_THRESHOLD 500U
#define JOYSTICK_HIGH_THRESHOLD 3500U
#define JOYSTICK_CENTER_LOW 1500U
#define JOYSTICK_CENTER_HIGH 2500U
#define BUTTON_DEBOUNCE_MS 30U
#define CONTROLLER_PROCESS_INTERVAL_MS 10U

typedef enum {
    JOYSTICK_NONE,
    JOYSTICK_UP,
    JOYSTICK_DOWN,
    JOYSTICK_LEFT,
    JOYSTICK_RIGHT
} JoystickDirection_t;

static uint16_t adc_buffer[2];
static volatile uint8_t controller_button_event_pending;
static volatile uint32_t controller_button_last_edge_tick;
static volatile uint32_t emergency_button_last_edge_tick;
static GPIO_TypeDef *const user_button_ports[] = {
    GPIOF, GPIOF, GPIOF, GPIOG
};
static const uint16_t user_button_pins[] = {
    user_btn1_Pin, user_btn2_Pin, user_btn3_Pin, user_btn4_Pin
};
static uint32_t user_button_changed_ticks[4];
static uint8_t user_button_candidate_pressed[4];
static uint8_t user_button_pressed[4];
static uint8_t y_axis_locked;
static uint8_t x_axis_locked;
static uint8_t selected_setting;
static uint8_t setting_editing;
static uint8_t draft_option;
static MachineSettingsGroup_t machine_settings_group;

volatile uint8_t controller_button_pressed;
volatile uint8_t emergency_button_pressed;

int item_selected = 0;
uint8_t active_screen = MENU_SCREEN_MENU;

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == controller_b_Pin) {
        controller_button_last_edge_tick = HAL_GetTick();
    } else if (GPIO_Pin == emergency_btn_Pin) {
        emergency_button_last_edge_tick = HAL_GetTick();
    }
}

uint8_t Controller_TakeButtonEvent(void)
{
    uint8_t event_pending;
    uint32_t primask = __get_PRIMASK();

    // Clear the ISR-set event atomically so a new click is not lost.
    __disable_irq();
    event_pending = controller_button_event_pending;
    controller_button_event_pending = 0;
    __set_PRIMASK(primask);

    return event_pending;
}

static void Controller_SendMenuUpdate(void)
{
    Menu_SendUpdate(active_screen, item_selected, selected_setting,
                    setting_editing, draft_option, machine_settings_group);
}

static uint8_t Controller_GetSettingIndex(void)
{
    if (item_selected == PROGRAM_MACHINE &&
        machine_settings_group != MACHINE_SETTINGS_GROUP_MAIN) {
        return MachineSettings_GetSettingIndex(machine_settings_group,
                                               selected_setting);
    }
    return selected_setting;
}

static void Controller_UpdateButtonLeds(void)
{
    const uint8_t user_button_any_pressed =
        user_button_pressed[0] || user_button_pressed[1] ||
        user_button_pressed[2] || user_button_pressed[3];

    HAL_GPIO_WritePin(LD1_GPIO_Port, LD1_Pin,
                      controller_button_pressed ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin,
                      emergency_button_pressed ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin,
                      user_button_any_pressed ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void Controller_DebounceButton(GPIO_TypeDef *gpio_port, uint16_t pin,
                                      volatile uint32_t *last_edge_tick,
                                      volatile uint8_t *pressed_state,
                                      uint8_t generate_click_event)
{
    const uint32_t primask = __get_PRIMASK();

    // Sample only after the interrupt line has stayed quiet for the debounce period.
    __disable_irq();
    const uint32_t now = HAL_GetTick();
    if ((uint32_t)(now - *last_edge_tick) >= BUTTON_DEBOUNCE_MS) {
        const uint8_t is_pressed =
            HAL_GPIO_ReadPin(gpio_port, pin) == GPIO_PIN_RESET;

        if (is_pressed != *pressed_state) {
            *pressed_state = is_pressed;
            if (generate_click_event && is_pressed) {
                controller_button_event_pending = 1;
            }
        }
    }
    __set_PRIMASK(primask);
}

static void Controller_UpdateButtonStates(void)
{
    Controller_DebounceButton(controller_b_GPIO_Port, controller_b_Pin,
                              &controller_button_last_edge_tick,
                              &controller_button_pressed, 1);
    Controller_DebounceButton(emergency_btn_GPIO_Port, emergency_btn_Pin,
                              &emergency_button_last_edge_tick,
                              &emergency_button_pressed, 0);
    const uint32_t now = HAL_GetTick();
    for (uint32_t i = 0; i < 4; ++i) {
        const uint8_t is_pressed =
            HAL_GPIO_ReadPin(user_button_ports[i], user_button_pins[i]) ==
            GPIO_PIN_RESET;

        if (is_pressed != user_button_candidate_pressed[i]) {
            user_button_candidate_pressed[i] = is_pressed;
            user_button_changed_ticks[i] = now;
        } else if (is_pressed != user_button_pressed[i] &&
                   (uint32_t)(now - user_button_changed_ticks[i]) >=
                       BUTTON_DEBOUNCE_MS) {
            user_button_pressed[i] = is_pressed;
        }
    }
}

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

static uint8_t Controller_HandleVerticalInput(JoystickDirection_t direction)
{
    if (active_screen == MENU_SCREEN_MENU) {
        if (direction == JOYSTICK_UP) {
            item_selected = (item_selected + NUM_ITEMS - 1) % NUM_ITEMS;
        } else if (direction == JOYSTICK_DOWN) {
            item_selected = (item_selected + 1) % NUM_ITEMS;
        } else {
            return 0;
        }

        selected_setting = 0;
        setting_editing = 0;
        machine_settings_group = MACHINE_SETTINGS_GROUP_MAIN;
        return 1;
    }

    if (active_screen == MENU_SCREEN_SETTINGS && !setting_editing &&
        (direction == JOYSTICK_UP || direction == JOYSTICK_DOWN)) {
        const uint8_t setting_count = item_selected == PROGRAM_MACHINE
            ? (machine_settings_group == MACHINE_SETTINGS_GROUP_MAIN
                ? MachineSettings_GetMainRowCount()
                : MachineSettings_GetGroupSettingCount(machine_settings_group))
            : ProgramSettings_GetCount((ProgramId_t)item_selected);

        if (setting_count == 0) {
            return 0;
        }

        if (direction == JOYSTICK_UP) {
            selected_setting = (selected_setting + setting_count - 1) % setting_count;
        } else {
            selected_setting = (selected_setting + 1) % setting_count;
        }
        return 1;
    }

    return 0;
}

static uint8_t Controller_CycleDraftOption(uint8_t forward)
{
    const uint8_t option_count = ProgramSettings_GetOptionCount(
        (ProgramId_t)item_selected, Controller_GetSettingIndex());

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

static uint8_t Controller_HandleHorizontalInput(JoystickDirection_t direction)
{
    if (direction == JOYSTICK_RIGHT) {
        if (active_screen == MENU_SCREEN_MENU) {
            active_screen = MENU_SCREEN_SETTINGS;
            selected_setting = 0;
            setting_editing = 0;
            machine_settings_group = MACHINE_SETTINGS_GROUP_MAIN;
            return 1;
        }

        if (active_screen == MENU_SCREEN_SETTINGS) {
            if (setting_editing) {
                // Edits remain a draft until the controller button confirms them.
                return Controller_CycleDraftOption(1);
            }

            if (item_selected == PROGRAM_MACHINE &&
                machine_settings_group != MACHINE_SETTINGS_GROUP_MAIN) {
                return 0;
            }

            active_screen = MENU_SCREEN_ITEM;
            ProgramRun_Start((ProgramId_t)item_selected);
            return 1;
        }
    } else if (direction == JOYSTICK_LEFT) {
        if (active_screen == MENU_SCREEN_SETTINGS) {
            if (setting_editing) {
                return Controller_CycleDraftOption(0);
            }

            if (item_selected == PROGRAM_MACHINE &&
                machine_settings_group != MACHINE_SETTINGS_GROUP_MAIN) {
                const uint8_t parent_row = MachineSettings_GetMainRowForGroup(
                    machine_settings_group);
                machine_settings_group = MACHINE_SETTINGS_GROUP_MAIN;
                selected_setting = parent_row;
                return 1;
            }

            active_screen = MENU_SCREEN_MENU;
            return 1;
        }

        if (active_screen == MENU_SCREEN_ITEM) {
            ProgramRun_Stop();
            if (item_selected == PROGRAM_MACHINE) {
                Machine_Stop();
            }
            active_screen = MENU_SCREEN_SETTINGS;
            return 1;
        }
    }

    return 0;
}

static uint8_t Controller_HandleButtonClick(void)
{
    if (active_screen != MENU_SCREEN_SETTINGS) {
        return 0;
    }

    if (item_selected == PROGRAM_MACHINE &&
        machine_settings_group == MACHINE_SETTINGS_GROUP_MAIN &&
        !setting_editing) {
        if (selected_setting < 3) {
            draft_option = ProgramSettings_GetOptionIndex(
                PROGRAM_MACHINE, selected_setting);
            setting_editing = 1;
            return 1;
        }

        const uint8_t group =
            MachineSettings_GetMainGroupAtRow(selected_setting);
        if (group >= MACHINE_SETTINGS_GROUP_DOOR &&
            group <= MACHINE_SETTINGS_GROUP_SIGNALS) {
            machine_settings_group = (MachineSettingsGroup_t)group;
            selected_setting = 0;
            setting_editing = 0;
            return 1;
        }
        return 0;
    }

    if (setting_editing) {
        ProgramSettings_SetOptionIndex((ProgramId_t)item_selected,
                                       Controller_GetSettingIndex(),
                                       draft_option);
        setting_editing = 0;
    } else {
        draft_option =
            ProgramSettings_GetOptionIndex((ProgramId_t)item_selected,
                                           Controller_GetSettingIndex());
        setting_editing = 1;
    }
    return 1;
}

void Controller_Init(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    controller_button_pressed =
        HAL_GPIO_ReadPin(controller_b_GPIO_Port, controller_b_Pin) == GPIO_PIN_RESET;
    emergency_button_pressed =
        HAL_GPIO_ReadPin(emergency_btn_GPIO_Port, emergency_btn_Pin) == GPIO_PIN_RESET;
    const uint32_t now = HAL_GetTick();
    controller_button_last_edge_tick = now;
    emergency_button_last_edge_tick = controller_button_last_edge_tick;
    for (uint32_t i = 0; i < 4; ++i) {
        user_button_pressed[i] =
            HAL_GPIO_ReadPin(user_button_ports[i], user_button_pins[i]) ==
            GPIO_PIN_RESET;
        user_button_candidate_pressed[i] = user_button_pressed[i];
        user_button_changed_ticks[i] = now;
    }
    __set_PRIMASK(primask);

    ProgramSettings_Init();

    // ADC1 DMA continuously refreshes Y in slot 0 and X in slot 1.
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buffer, 2);

    Controller_SendMenuUpdate();
}

void Controller_Process(void)
{
    Controller_UpdateButtonStates();

    const uint32_t raw_y = adc_buffer[0];
    const uint32_t raw_x = adc_buffer[1];
    const uint8_t button_clicked = Controller_TakeButtonEvent();
    const JoystickDirection_t vertical_direction =
        Controller_ReadAxisDirection(raw_y, &y_axis_locked,
                                     JOYSTICK_UP, JOYSTICK_DOWN);
    const JoystickDirection_t horizontal_direction =
        Controller_ReadAxisDirection(raw_x, &x_axis_locked,
                                     JOYSTICK_LEFT, JOYSTICK_RIGHT);
    uint8_t update_needed = 0;

    Controller_UpdateButtonLeds();

    if (Controller_HandleVerticalInput(vertical_direction)) {
        update_needed = 1;
    }
    if (Controller_HandleHorizontalInput(horizontal_direction)) {
        update_needed = 1;
    }
    if (button_clicked && Controller_HandleButtonClick()) {
        update_needed = 1;
    }

    if (update_needed) {
        Controller_SendMenuUpdate();
    }

    osDelay(CONTROLLER_PROCESS_INTERVAL_MS);
}
