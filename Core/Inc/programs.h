#ifndef PROGRAMS_H
#define PROGRAMS_H

#include <stdint.h>

void Camera_Init(void);
void Camera_Process(void);
uint32_t Camera_GetRecordingSeconds(void);

void Door_Init(void);
void Door_Process(void);

void Gripper_Init(void);
void Gripper_Process(void);

#endif
