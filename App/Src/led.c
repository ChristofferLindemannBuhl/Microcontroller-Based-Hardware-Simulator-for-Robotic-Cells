#include "led.h"

#include "main.h"
#include "tim.h"

#define PHASE_1_DURATION_MS 1000U
#define PHASE_2_DURATION_MS 500U
#define EMERGENCY_LED_CYCLE_DURATION_MS (PHASE_1_DURATION_MS + PHASE_2_DURATION_MS)

static uint8_t emergency_active;
static uint8_t emergency_last_duty;
static uint32_t emergency_cycle_started_at;

void Led_SetEmergencyDuty(uint8_t duty_percent)
{
    uint32_t period;
    uint32_t pulse;

    if (duty_percent > 100U) {
        Error_Handler();
        return;
    }

    period = __HAL_TIM_GET_AUTORELOAD(&htim10);
    pulse = ((period + 1U) * duty_percent) / 100U;
    if (pulse > period) {
        pulse = period;
    }

    __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, pulse);
}

void Led_Init(void)
{
    emergency_active = 0U;
    emergency_last_duty = UINT8_MAX;
    emergency_cycle_started_at = HAL_GetTick();
    Led_SetEmergencyDuty(0U);

    if (HAL_TIM_PWM_Start(&htim10, TIM_CHANNEL_1) != HAL_OK) {
        Error_Handler();
    }
}

void Led_SetEmergencyActive(uint8_t active)
{
    if (active == 0U) {
        emergency_active = 0U;
        emergency_last_duty = 0U;
        Led_SetEmergencyDuty(0U);
        return;
    }

    if (emergency_active == 0U) {
        emergency_cycle_started_at = HAL_GetTick();
        emergency_last_duty = UINT8_MAX;
    }
    emergency_active = 1U;
}

void Led_Process(void)
{
    uint32_t elapsed;
    uint8_t duty_percent;

    if (emergency_active == 0U) {
        return;
    }

    elapsed = (HAL_GetTick() - emergency_cycle_started_at) %
              EMERGENCY_LED_CYCLE_DURATION_MS;
    if (elapsed < PHASE_1_DURATION_MS) {
        // Phase 1: Constant 100% for 1 second
        duty_percent = 100U;
    } else {
        // Phase 2: Linear ramp down from 100% to 0% and back to 100%
        uint32_t ramp_elapsed = elapsed - PHASE_1_DURATION_MS;
        uint32_t half_phase = PHASE_2_DURATION_MS / 2U;
        
        if (ramp_elapsed < half_phase) {
            // First half: ramp down from 100% to 0%
            duty_percent = (uint8_t)(100U - ((ramp_elapsed * 100U) / half_phase));
        } else {
            // Second half: ramp up from 0% to 100%
            uint32_t up_elapsed = ramp_elapsed - half_phase;
            duty_percent = (uint8_t)((up_elapsed * 100U) / half_phase);
        }
    }
    
    if (duty_percent != emergency_last_duty) {
        Led_SetEmergencyDuty(duty_percent);
        emergency_last_duty = duty_percent;
    }
}

/* This was useful for testing buttons earlier 

void Led_ToggleBuiltin(LedBuiltin_t led)
{
    uint16_t pin;

    switch (led) {
        case LED_BUILTIN_USER:
            pin = LD1_Pin;
            break;
        case LED_BUILTIN_EMERGENCY:
            pin = LD2_Pin;
            break;
        case LED_BUILTIN_CONTROLLER:
            pin = LD3_Pin;
            break;
        default:
            Error_Handler();
            return;
    }

    HAL_GPIO_TogglePin(LD1_GPIO_Port, pin);
}
*/