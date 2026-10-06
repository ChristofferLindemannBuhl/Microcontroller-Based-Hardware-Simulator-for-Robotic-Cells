#ifndef PROGRAMS_H
#define PROGRAMS_H

#include <stdint.h>
#include "program_settings.h"

#define GRIPPER_SETTING_COUNT 7
#define DOOR_SETTING_COUNT 7
#define CAMERA_SETTING_COUNT 7

extern const ProgramSettingDescriptor_t Gripper_Settings[GRIPPER_SETTING_COUNT];
extern const ProgramSettingDescriptor_t Door_Settings[DOOR_SETTING_COUNT];
extern const ProgramSettingDescriptor_t Camera_Settings[CAMERA_SETTING_COUNT];

void Camera_Init(void);
void Camera_Process(void);
uint32_t Camera_GetRecordingSeconds(void);

void Door_Init(void);
void Door_Process(void);
uint8_t Door_GetInput1(void);

void Gripper_Init(void);
void Gripper_Process(void);
uint8_t Gripper_GetOutput1(void);

#endif
