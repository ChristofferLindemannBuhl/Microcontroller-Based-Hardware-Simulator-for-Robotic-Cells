/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    controller.c
  * @brief   This file provides code for joystick controller handling and 
  *          menu navigation logic.
  ******************************************************************************
  */
/* USER CODE END Header */

#include "controller.h"
#include "adc.h"
#include "menu.h"
#include "program_run.h"
#include "cmsis_os2.h"


/* Private variables ---------------------------------------------------------*/
static uint16_t adc_buffer[2];
static uint32_t raw_x = 0;
static uint32_t raw_y = 0;
static volatile uint8_t controller_button_event_pending;
volatile uint8_t controller_button_pressed;
volatile uint8_t emergency_button_pressed;

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == controller_b_Pin) {
        controller_button_pressed =
            HAL_GPIO_ReadPin(controller_b_GPIO_Port, controller_b_Pin) == GPIO_PIN_RESET;
        if (controller_button_pressed) {
            controller_button_event_pending = 1;
        }
    } else if (GPIO_Pin == emergency_btn_Pin) {
        emergency_button_pressed =
            HAL_GPIO_ReadPin(emergency_btn_GPIO_Port, emergency_btn_Pin) == GPIO_PIN_RESET;
    }
}

uint8_t Controller_TakeButtonEvent(void)
{
    uint8_t event_pending;
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    event_pending = controller_button_event_pending;
    controller_button_event_pending = 0;
    __set_PRIMASK(primask);

    return event_pending;
}

/* State variables owned by the controller */
int item_selected = 0;
uint8_t active_screen = 0;

/* Controller Initialization */
void Controller_Init(void)
{

    // These are just testing the buttons.
    controller_button_pressed = HAL_GPIO_ReadPin(controller_b_GPIO_Port, controller_b_Pin) == GPIO_PIN_RESET;
    emergency_button_pressed = HAL_GPIO_ReadPin(emergency_btn_GPIO_Port, emergency_btn_Pin) == GPIO_PIN_RESET;

    // Start ADC in circular DMA mode
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buffer, 2);
    
    // Trigger an initial draw on boot
    Menu_SendUpdate(active_screen, item_selected);
}

/* Process Joystick Input and Update Menu State */
void Controller_Process(void)
{
    HAL_GPIO_WritePin(LD1_GPIO_Port, LD1_Pin,
                      controller_button_pressed ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin,
                      emergency_button_pressed ? GPIO_PIN_SET : GPIO_PIN_RESET);

    // Read Joystick ADC values from DMA background buffer
    raw_y = adc_buffer[0]; // Channel 3 (Rank 1 - Y Axis)
    raw_x = adc_buffer[1]; // Channel 10 (Rank 2 - X Axis)

    // Uncomment for debugging if needed
    // printf("X: %lu, Y: %lu\n", raw_x, raw_y);

    // Static variables to lock the axis until returned to center (edge-trigger)
    static uint8_t y_axis_locked = 0;
    static uint8_t x_axis_locked = 0;
    
    // Flag to check if we need to send data to the display queue
    uint8_t update_needed = 0;

    /* -----------------------------------------------------------------
     * Y-Axis Logic (UP / DOWN Navigation)
     * ----------------------------------------------------------------- */
    if (raw_y < 500 && !y_axis_locked) 
    {
        y_axis_locked = 1; // Lock until stick returns to center
        
        // Only scroll UP if on the main menu
        if (!active_screen)
        {
            item_selected--;
            if (item_selected < 0) 
            {
                item_selected = NUM_ITEMS - 1; 
            }
            update_needed = 1;
        }
    }
    else if (raw_y > 3500 && !y_axis_locked) 
    {
        y_axis_locked = 1; // Lock until stick returns to center

        // Only scroll DOWN if on the main menu
        if (!active_screen)
        {
            item_selected++;
            if (item_selected >= NUM_ITEMS) 
            {
                item_selected = 0; 
            }
            update_needed = 1;
        }
    }
    else if (raw_y > 1500 && raw_y < 2500) 
    {
        y_axis_locked = 0; // Unlock when joystick returns to center deadzone
    }

    /* -----------------------------------------------------------------
     * X-Axis Logic (LEFT = BACK / RIGHT = SELECT)
     * ----------------------------------------------------------------- */
    if (raw_x > 3500 && !x_axis_locked) 
    {
        x_axis_locked = 1; // Lock until stick returns to center

        // Push RIGHT: Enter item screen (Only if currently on main menu)
        if (!active_screen)
        {
            active_screen = 1;
            ProgramRun_Start((ProgramId_t)item_selected);
            update_needed = 1;
        }
    }
    else if (raw_x < 500 && !x_axis_locked) 
    {
        x_axis_locked = 1; // Lock until stick returns to center

        // Push LEFT: Go back to main menu (Only if currently inside an item screen)
        if (active_screen)
        {
            ProgramRun_Stop();
            active_screen = 0;
            update_needed = 1;
        }
    }
    else if (raw_x > 1500 && raw_x < 2500) 
    {
        x_axis_locked = 0; // Unlock when joystick returns to center deadzone
    }

    // If state changed, send it to the queue
    if (update_needed) 
    {
        Menu_SendUpdate(active_screen, item_selected);
    }
    
    osDelay(50);

}