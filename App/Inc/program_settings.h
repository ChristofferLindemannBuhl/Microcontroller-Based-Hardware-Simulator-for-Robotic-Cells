#ifndef PROGRAM_SETTINGS_H
#define PROGRAM_SETTINGS_H

#include <stdint.h>
#include "program_run.h"

#define PROGRAM_SETTINGS_MAX_COUNT UINT8_MAX

typedef struct {
    const char *label;
    int32_t value;
} ProgramSettingOption_t;

typedef struct {
    const char *name;
    const ProgramSettingOption_t *options;
    uint8_t option_count;
    uint8_t default_option;
} ProgramSettingDescriptor_t;

void ProgramSettings_Init(void);
uint8_t ProgramSettings_GetCount(ProgramId_t program);
const char *ProgramSettings_GetName(ProgramId_t program, uint8_t setting);
uint8_t ProgramSettings_GetOptionIndex(ProgramId_t program, uint8_t setting);
uint8_t ProgramSettings_GetOptionCount(ProgramId_t program, uint8_t setting);
const char *ProgramSettings_GetOptionLabel(ProgramId_t program, uint8_t setting,
                                           uint8_t option);
int32_t ProgramSettings_GetValue(ProgramId_t program, uint8_t setting);
void ProgramSettings_SetOptionIndex(ProgramId_t program, uint8_t setting,
                                    uint8_t option);

#endif
