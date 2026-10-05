/**
  ******************************************************************************
  * @file    plc_io.c
  * @brief   This file handles SPI communication and 24V I/O for the PLC shield.
  ******************************************************************************
  */

#include "plc_io.h"
#include "spi.h"
#include "main.h"
#include "cmsis_os.h"
#include <stdio.h>

/* Global Shared Variables (Protected) */
static uint8_t global_output_register = 0x00; // Tracks states of all 8 outputs
static uint8_t global_input_register  = 0x00; // Tracks states of all 8 inputs

/* FreeRTOS Mutex handle to ensure thread safety */
static osMutexId_t plcIoMutexHandle;

/* Buffers for SPI communication */
static uint8_t spi_tx_buffer[1] = {0};
static uint8_t spi_rx_buffer[1] = {0};

/**
  * @brief  Calculates the 16-bit SPI payload with correct parity for the VNI8200XP.
  */
void VNI8200XP_PreparePacket(uint8_t output_byte, uint8_t *p_tx_buffer)
{
    p_tx_buffer[0] = output_byte;

    uint8_t in0 = (output_byte >> 0) & 0x01;
    uint8_t in1 = (output_byte >> 1) & 0x01;
    uint8_t in2 = (output_byte >> 2) & 0x01;
    uint8_t in3 = (output_byte >> 3) & 0x01;
    uint8_t in4 = (output_byte >> 4) & 0x01;
    uint8_t in5 = (output_byte >> 5) & 0x01;
    uint8_t in6 = (output_byte >> 6) & 0x01;
    uint8_t in7 = (output_byte >> 7) & 0x01;

    uint8_t p0  = in0 ^ in1 ^ in2 ^ in3 ^ in4 ^ in5 ^ in6 ^ in7;
    uint8_t p1  = in1 ^ in3 ^ in5 ^ in7;
    uint8_t p2  = in0 ^ in2 ^ in4 ^ in6;
    uint8_t np0 = !p0;

    p_tx_buffer[1] = (p2 << 3) | (p1 << 2) | (p0 << 1) | (np0 & 0x01);
}

/* PLC I/O Initialization */
void PlcIo_Init(void)
{
    // Create the Mutex to allow thread-safe reading/writing
    const osMutexAttr_t mutex_attr = {
        "plcIoMutex",
        osMutexRecursive | osMutexPrioInherit,
        NULL,
        0U
    };
    plcIoMutexHandle = osMutexNew(&mutex_attr);

    // Ensure output enable is HIGH at startup (enables VNI8200XP blocks)
    HAL_GPIO_WritePin(SPI_OUT_EN_GPIO_Port, SPI_OUT_EN_Pin, GPIO_PIN_SET);

    // Set Chip Select pins HIGH (deselected)
    HAL_GPIO_WritePin(SPI_CS1_GPIO_Port, SPI_CS1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(SPI_CS2_GPIO_Port, SPI_CS2_Pin, GPIO_PIN_SET);
}

/**
  * @brief  Public API called from other tasks to safely turn a channel ON or OFF.
  * @param  output_num: Target channel number (1 to 8)
  * @param  state: Desired logic state (1 = ON/24V, 0 = OFF/0V)
  */
void PlcIo_WriteOutput(uint8_t output_num, uint8_t state)
{
    // Sanity boundary filtering
    if (output_num < 1 || output_num > 8) return;

    // Mutex locking prevents corruption if two tasks write simultaneously
    if (osMutexAcquire(plcIoMutexHandle, osWaitForever) == osOK)
    {
        uint8_t bit_mask = (1 << (output_num - 1));

        if (state)
        {
            global_output_register |= bit_mask;   // Set specific bit to 1
        }
        else
        {
            global_output_register &= ~bit_mask;  // Clear specific bit to 0
        }

        osMutexRelease(plcIoMutexHandle);
    }
}

/**
  * @brief  Public API called from other tasks to check if an input is active.
  * @param  input_num: Target sensor channel (1 to 8)
  * @retval 1 if active (24V detected), 0 if inactive
  */
uint8_t PlcIo_ReadInput(uint8_t input_num)
{
    if (input_num < 1 || input_num > 8) return 0;

    uint8_t status = 0;
    if (osMutexAcquire(plcIoMutexHandle, osWaitForever) == osOK)
    {
        status = (global_input_register >> (input_num - 1)) & 0x01;
        osMutexRelease(plcIoMutexHandle);
    }
    return status;
}

/* Cyclic I/O Processing Function (called from background PlcIoTask every 20ms) */
void PlcIo_Process(void)
{
    /* -----------------------------------------------------------------
     * Read Inputs (Using CS1 for the input chip)
     * ----------------------------------------------------------------- */
    HAL_GPIO_WritePin(SPI_CS1_GPIO_Port, SPI_CS1_Pin, GPIO_PIN_RESET);

    if (HAL_SPI_TransmitReceive(&hspi1, spi_tx_buffer, spi_rx_buffer, 1, 10) == HAL_OK)
    {
        if (osMutexAcquire(plcIoMutexHandle, osWaitForever) == osOK)
        {
            global_input_register = spi_rx_buffer[0]; // Safely save current input states
            osMutexRelease(plcIoMutexHandle);
        }
    }
    HAL_GPIO_WritePin(SPI_CS1_GPIO_Port, SPI_CS1_Pin, GPIO_PIN_SET);

    /* -----------------------------------------------------------------
    * Write Output to the Robot (Using CS2 for the output chip)
    * ----------------------------------------------------------------- */
    uint8_t local_out_byte = 0;

    // Grab a local copy of the target output byte layout safely
    if (osMutexAcquire(plcIoMutexHandle, osWaitForever) == osOK)
    {
        local_out_byte = global_output_register;
        osMutexRelease(plcIoMutexHandle);
    }

    HAL_GPIO_WritePin(SPI_CS2_GPIO_Port, SPI_CS2_Pin, GPIO_PIN_RESET);

    uint8_t out_tx_buffer[2] = {0};
    uint8_t out_rx_buffer[2] = {0};

    // Build package utilizing current protected state parameters
    VNI8200XP_PreparePacket(local_out_byte, out_tx_buffer); 

    if (HAL_SPI_TransmitReceive(&hspi1, out_tx_buffer, out_rx_buffer, 2, 10) != HAL_OK)
    {
        printf("SPI CS2 Error\n");
    }

    HAL_GPIO_WritePin(SPI_CS2_GPIO_Port, SPI_CS2_Pin, GPIO_PIN_SET);

    // Run every 20ms to consistently feed the watchdog
    osDelay(20);
}
