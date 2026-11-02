#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>

typedef enum {
    BUTTON_PROGRAM_USER_1 = 1U << 0,
    BUTTON_PROGRAM_USER_2 = 1U << 1,
    BUTTON_PROGRAM_USER_3 = 1U << 2,
    BUTTON_PROGRAM_USER_4 = 1U << 3
} ButtonProgramEvent_t;

#ifdef __cplusplus
extern "C" {
#endif

void Button_Init(void);
void Button_Process(void);
uint8_t Button_TakeControllerPress(void);
uint8_t Button_TakeProgramEvents(void);
uint8_t Button_IsEmergencyActive(void);

#ifdef __cplusplus
}
#endif

#endif