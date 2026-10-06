/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    controller.h
  * @brief   This file contains all the function prototypes for
  *          the controller.c file
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void Controller_Init(void);
void Controller_Process(void);
uint8_t Controller_TakeButtonEvent(void);

#ifdef __cplusplus
}
#endif

#endif /* CONTROLLER_H */