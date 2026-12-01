
#ifndef STMPE811_H
#define STMPE811_H

#include "main.h"

/* Dirección I2C de STMPE811 para HAL */
#define STMPE811_I2C_ADDRESS  0x82U

/* Inicialización del controlador táctil */
HAL_StatusTypeDef STMPE811_Init(void);

HAL_StatusTypeDef STMPE811_IsTouched(uint8_t *touched);
HAL_StatusTypeDef STMPE811_FlushFIFO(void);
HAL_StatusTypeDef STMPE811_ClearIdleFIFO(void);

HAL_StatusTypeDef STMPE811_ReadRaw(
    uint16_t *x,
    uint16_t *y,
    uint8_t *valid
);

HAL_StatusTypeDef STMPE811_ReadPixel(
    uint16_t *x,
    uint16_t *y,
    uint8_t *valid
);

#endif
