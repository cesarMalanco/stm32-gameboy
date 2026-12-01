
#ifndef ILI9341_H
#define ILI9341_H

#include "main.h"

/* Dimensiones de pantalla */
#define ILI9341_WIDTH   240U
#define ILI9341_HEIGHT  320U

/* Comunicación SPI5 */
HAL_StatusTypeDef ILI9341_WriteCommand(uint8_t command);
HAL_StatusTypeDef ILI9341_WriteData(uint8_t data);

/* Inicialización completa: se implementará después */
HAL_StatusTypeDef ILI9341_Init(void);

#endif /* ILI9341_H */
