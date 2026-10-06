#ifndef PLC_IO_H
#define PLC_IO_H

#include <stdint.h>

void PlcIo_Init(void);
void PlcIo_Process(void);

/* Public API Functions for other tasks */
void PlcIo_WriteOutput(uint8_t output_num, uint8_t state);
uint8_t PlcIo_ReadInput(uint8_t input_num);

#endif