
#ifndef SD_SPI_H
#define SD_SPI_H

#include "stm32f4xx_hal.h"
#include <stdint.h>

#define SD_SPI_BLOCK_SIZE 512U

/* Inicializar la tarjeta microSD */
HAL_StatusTypeDef SD_SPI_Init(void);

/* Leer un sector de 512 bytes */
HAL_StatusTypeDef SD_SPI_ReadBlock(
    uint32_t sector,
    uint8_t *buffer
);

HAL_StatusTypeDef SD_SPI_ReadBlocks(uint32_t sector, uint8_t *buffer, uint32_t count);

/* Consultar el numero de sectores */
uint32_t SD_SPI_GetSectorCount(void);

/* Consultar si la tarjeta esta inicializada */
uint8_t SD_SPI_IsReady(void);

#endif
