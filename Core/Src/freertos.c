/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "controller.h"
#include "menu.h"
#include "plc_io.h"
#include "program_run.h"
#include "programs.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
static volatile ProgramId_t program_selected = PROGRAM_MACHINE;
static volatile uint8_t program_needs_init = 1;

/* USER CODE END Variables */
/* Definitions for ControllerTask */
osThreadId_t ControllerTaskHandle;
const osThreadAttr_t ControllerTask_attributes = {
  .name = "ControllerTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for MenuTask */
osThreadId_t MenuTaskHandle;
const osThreadAttr_t MenuTask_attributes = {
  .name = "MenuTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for PlcIoTask */
osThreadId_t PlcIoTaskHandle;
const osThreadAttr_t PlcIoTask_attributes = {
  .name = "PlcIoTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for ProgramRunTask */
osThreadId_t ProgramRunTaskHandle;
const osThreadAttr_t ProgramRunTask_attributes = {
  .name = "ProgramRunTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for MenuQueue */
osMessageQueueId_t MenuQueueHandle;
const osMessageQueueAttr_t MenuQueue_attributes = {
  .name = "MenuQueue"
};
/* Definitions for ssd1306_dma_sem */
osSemaphoreId_t ssd1306_dma_semHandle;
const osSemaphoreAttr_t ssd1306_dma_sem_attributes = {
  .name = "ssd1306_dma_sem"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartControllerTask(void *argument);
void StartMenuTask(void *argument);
void StartPlcIoTask(void *argument);
void StartProgramRunTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* creation of ssd1306_dma_sem */
  ssd1306_dma_semHandle = osSemaphoreNew(1, 1, &ssd1306_dma_sem_attributes);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of MenuQueue */
  MenuQueueHandle = osMessageQueueNew (16, sizeof(uint32_t), &MenuQueue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of ControllerTask */
  ControllerTaskHandle = osThreadNew(StartControllerTask, NULL, &ControllerTask_attributes);

  /* creation of MenuTask */
  MenuTaskHandle = osThreadNew(StartMenuTask, NULL, &MenuTask_attributes);

  /* creation of PlcIoTask */
  PlcIoTaskHandle = osThreadNew(StartPlcIoTask, NULL, &PlcIoTask_attributes);

  /* creation of ProgramRunTask */
  ProgramRunTaskHandle = osThreadNew(StartProgramRunTask, NULL, &ProgramRunTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartControllerTask */
/**
  * @brief  Function implementing the ControllerTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartControllerTask */
void StartControllerTask(void *argument)
{
  /* USER CODE BEGIN StartControllerTask */
  /* Initialize DMA and controller state before the loop starts */
  Controller_Init();

  /* Infinite loop */
  for(;;)
  {
    Controller_Process();
  }
  /* USER CODE END StartControllerTask */
}

/* USER CODE BEGIN Header_StartMenuTask */
/**
* @brief Function implementing the MenuTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartMenuTask */
void StartMenuTask(void *argument)
{
  /* USER CODE BEGIN StartMenuTask */
  Menu_Init();
  /* Infinite loop */
  for(;;)
  {
    Menu_Process();
  }
  /* USER CODE END StartMenuTask */
}

/* USER CODE BEGIN Header_StartPlcIoTask */
/**
* @brief Function implementing the PlcIoTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartPlcIoTask */
void StartPlcIoTask(void *argument)
{
  /* USER CODE BEGIN StartPlcIoTask */
  PlcIo_Init();
  /* Infinite loop */
  for(;;)
  {
    PlcIo_Process();
  }
  /* USER CODE END StartPlcIoTask */
}

/* USER CODE BEGIN Header_StartProgramRunTask */
/**
* @brief Function implementing the ProgramRunTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartProgramRunTask */
void StartProgramRunTask(void *argument)
{
  /* USER CODE BEGIN StartProgramRunTask */
  (void)argument;

  if (osThreadSuspend(osThreadGetId()) != osOK) {
    Error_Handler();
  }

  /* Infinite loop */
  for(;;)
  {
    if (program_needs_init) {
      switch (program_selected) {
        case PROGRAM_GRIPPER:
          Gripper_Init();
          break;
        case PROGRAM_DOOR_TEMPLATE:
          DoorTemplate_Init();
          break;
        case PROGRAM_CAMERA_TEMPLATE:
          CameraTemplate_Init();
          break;
        case PROGRAM_MACHINE:
          Machine_Init();
          break;
        default:
          Error_Handler();
          break;
      }
      program_needs_init = 0;
    }

    switch (program_selected) {
      case PROGRAM_GRIPPER:
        Gripper_Process();
        break;
      case PROGRAM_DOOR_TEMPLATE:
        DoorTemplate_Process();
        break;
      case PROGRAM_CAMERA_TEMPLATE:
        CameraTemplate_Process();
        break;
      case PROGRAM_MACHINE:
        Machine_Process();
        break;
      default:
        Error_Handler();
        break;
    }

    osDelay(10);
  }
  /* USER CODE END StartProgramRunTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

void ProgramRun_Start(ProgramId_t program)
{
  if (program < PROGRAM_MACHINE || program >= PROGRAM_COUNT ||
      ProgramRunTaskHandle == NULL) {
    Error_Handler();
    return;
  }

  program_selected = program;
  program_needs_init = 1;

  if (osThreadResume(ProgramRunTaskHandle) != osOK) {
    Error_Handler();
  }
}

void ProgramRun_Stop(void)
{
  if (ProgramRunTaskHandle == NULL ||
      osThreadSuspend(ProgramRunTaskHandle) != osOK) {
    Error_Handler();
  }
}

/* USER CODE END Application */
