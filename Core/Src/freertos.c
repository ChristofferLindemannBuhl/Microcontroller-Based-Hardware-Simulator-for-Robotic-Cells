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
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for PlcIoTask */
osThreadId_t PlcIoTaskHandle;
const osThreadAttr_t PlcIoTask_attributes = {
  .name = "PlcIoTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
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
  MenuQueueHandle = osMessageQueueNew (16, sizeof(uint16_t), &MenuQueue_attributes);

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

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

