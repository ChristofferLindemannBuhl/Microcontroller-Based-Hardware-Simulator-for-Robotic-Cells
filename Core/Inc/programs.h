#ifndef PROGRAMS_H
#define PROGRAMS_H

#include <stdint.h>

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
