#ifndef PROGRAM_TIMER_H
#define PROGRAM_TIMER_H

#include <stdint.h>

typedef struct {
    uint32_t started_at;
    uint32_t paused_at;
    uint8_t paused;
} ProgramTimer_t;

void ProgramTimer_Start(ProgramTimer_t *timer);
uint8_t ProgramTimer_Expired(const ProgramTimer_t *timer, uint32_t duration_ms);
void ProgramTimer_Pause(ProgramTimer_t *timer);
void ProgramTimer_Resume(ProgramTimer_t *timer);

#endif
