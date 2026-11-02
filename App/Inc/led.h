#ifndef LED_H
#define LED_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    LED_BUILTIN_USER,
    LED_BUILTIN_EMERGENCY,
    LED_BUILTIN_CONTROLLER
} LedBuiltin_t;

void Led_Init(void);
void Led_Process(void);
void Led_ToggleBuiltin(LedBuiltin_t led);
void Led_SetEmergencyDuty(uint8_t duty_percent);
void Led_SetEmergencyActive(uint8_t active);

#ifdef __cplusplus
}
#endif

#endif