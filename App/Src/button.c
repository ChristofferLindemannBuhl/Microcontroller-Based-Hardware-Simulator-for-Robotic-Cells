#include "button.h"

#include "led.h"
#include "main.h"
#include "menu.h"

#define BUTTON_DEBOUNCE_MS 30U

typedef enum {
    BUTTON_EVENT_USER_1,
    BUTTON_EVENT_USER_2,
    BUTTON_EVENT_USER_3,
    BUTTON_EVENT_USER_4,
    BUTTON_EVENT_EMERGENCY,
    BUTTON_EVENT_CONTROLLER,
    BUTTON_EVENT_COUNT
} ButtonEvent_t;

typedef struct {
    uint8_t candidate_pressed;
    uint8_t stable_pressed;
    uint32_t candidate_since;
} ButtonState_t;

static ButtonState_t button_states[BUTTON_EVENT_COUNT];
static volatile uint8_t button_edge_pending[BUTTON_EVENT_COUNT];
static volatile uint8_t emergency_active;
static uint8_t controller_press_pending;
static volatile uint8_t program_button_events;

/** Read the hardware pin for the requested button. */
static GPIO_PinState Button_ReadPin(ButtonEvent_t button)
{
    switch (button) {
        case BUTTON_EVENT_USER_1:
            return HAL_GPIO_ReadPin(user_btn1_GPIO_Port, user_btn1_Pin);
        case BUTTON_EVENT_USER_2:
            return HAL_GPIO_ReadPin(user_btn2_GPIO_Port, user_btn2_Pin);
        case BUTTON_EVENT_USER_3:
            return HAL_GPIO_ReadPin(user_btn3_GPIO_Port, user_btn3_Pin);
        case BUTTON_EVENT_USER_4:
            return HAL_GPIO_ReadPin(user_btn4_GPIO_Port, user_btn4_Pin);
        case BUTTON_EVENT_EMERGENCY:
            return HAL_GPIO_ReadPin(emergency_btn_GPIO_Port, emergency_btn_Pin);
        case BUTTON_EVENT_CONTROLLER:
            return HAL_GPIO_ReadPin(controller_b_GPIO_Port, controller_b_Pin);
        default:
            Error_Handler();
            return GPIO_PIN_SET;
    }
}

/** Record that an interrupt edge occurred for later debounce processing. */
static void Button_RecordEdge(ButtonEvent_t button)
{
    button_edge_pending[button] = 1U;
}

/** Queue an edge for program button 1. */
static void Button_User1_EXTIHandler(void)
{
    Button_RecordEdge(BUTTON_EVENT_USER_1);
}

/** Queue an edge for program button 2. */
static void Button_User2_EXTIHandler(void)
{
    Button_RecordEdge(BUTTON_EVENT_USER_2);
}

/** Queue an edge for program button 3. */
static void Button_User3_EXTIHandler(void)
{
    Button_RecordEdge(BUTTON_EVENT_USER_3);
}

/** Queue an edge for program button 4. */
static void Button_User4_EXTIHandler(void)
{
    Button_RecordEdge(BUTTON_EVENT_USER_4);
}

/** Queue an edge for the emergency button. */
static void Button_Emergency_EXTIHandler(void)
{
    Button_RecordEdge(BUTTON_EVENT_EMERGENCY);
}

/** Queue an edge for the controller button. */
static void Button_Controller_EXTIHandler(void)
{
    Button_RecordEdge(BUTTON_EVENT_CONTROLLER);
}

/** Initialize each button's debounce state from its current pin level. */
void Button_Init(void)
{
    const uint32_t now = HAL_GetTick();

    for (ButtonEvent_t button = BUTTON_EVENT_USER_1; button < BUTTON_EVENT_COUNT; button = (ButtonEvent_t)(button + 1)) {
        // Button inputs are active-low: RESET means pressed.
        const uint8_t pressed = Button_ReadPin(button) == GPIO_PIN_RESET ? 1U : 0U;
        button_states[button].candidate_pressed = pressed;
        button_states[button].stable_pressed = pressed;
        button_states[button].candidate_since = now;
        button_edge_pending[button] = 0U;
    }

    emergency_active = 0U;
    Led_SetEmergencyActive(0U);
}

/** Return whether the emergency button is currently active. */
uint8_t Button_IsEmergencyActive(void)
{
    return emergency_active;
}

/** Return and clear the pending controller-button press. */
uint8_t Button_TakeControllerPress(void)
{
    const uint8_t press_pending = controller_press_pending;
    controller_press_pending = 0U;
    return press_pending;
}

/** Atomically return and clear the accumulated program-button events. */
uint8_t Button_TakeProgramEvents(void)
{
    // Protect the shared event byte from updates by interrupt handlers.
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    const uint8_t events = program_button_events;
    program_button_events = 0U;
    __set_PRIMASK(primask);
    return events;
}

/** Route a GPIO interrupt to the handler for the pin that changed. */
void HAL_GPIO_EXTI_Callback(uint16_t gpio_pin)
{
    switch (gpio_pin) {
        case user_btn1_Pin:
            Button_User1_EXTIHandler();
            break;
        case user_btn2_Pin:
            Button_User2_EXTIHandler();
            break;
        case user_btn3_Pin:
            Button_User3_EXTIHandler();
            break;
        case user_btn4_Pin:
            Button_User4_EXTIHandler();
            break;
        case emergency_btn_Pin:
            Button_Emergency_EXTIHandler();
            break;
        case controller_b_Pin:
            Button_Controller_EXTIHandler();
            break;
        default:
            break;
    }
}

/** Debounce button inputs and publish events for newly confirmed presses. */
void Button_Process(void)
{
    const uint32_t now = HAL_GetTick();

    // Loop through all buttons
    for (ButtonEvent_t button = BUTTON_EVENT_USER_1; button < BUTTON_EVENT_COUNT; button = (ButtonEvent_t)(button + 1)) {
        ButtonState_t *const state = &button_states[button];
        // Consume the interrupt flag atomically; the pin is sampled below.
        uint32_t primask = __get_PRIMASK();
        __disable_irq();
        const uint8_t edge_pending = button_edge_pending[button];
        button_edge_pending[button] = 0U;
        __set_PRIMASK(primask);

        // Restart the debounce interval whenever an edge or pin-level change is seen.
        const uint8_t pressed = Button_ReadPin(button) == GPIO_PIN_RESET ? 1U : 0U;
        if (edge_pending != 0U || pressed != state->candidate_pressed) {
            state->candidate_pressed = pressed;
            state->candidate_since = now;
        }

        if (state->candidate_pressed == state->stable_pressed ||
            (now - state->candidate_since) < BUTTON_DEBOUNCE_MS) {
            continue;
        }

        // Publish press events only; releases update the stable state without an event.
        state->stable_pressed = state->candidate_pressed;
        if (state->stable_pressed == 0U) {
            continue;
        }

        if (button == BUTTON_EVENT_CONTROLLER) {
            controller_press_pending = 1U;
        } else if (button == BUTTON_EVENT_EMERGENCY) {
            emergency_active ^= 1U;
            Led_SetEmergencyActive(emergency_active);
            Menu_RequestRedraw();
        } else {
            program_button_events |= (uint8_t)(1U << button);
        }
    }
}