
#include "ili9341.h"
#include "spi.h"
#include "gpio.h"

/*
 * Envía un byte al ILI9341 mediante SPI5.
 *
 * is_data = 0: comando
 * is_data = 1: dato
 */
static HAL_StatusTypeDef ILI9341_SendByte(
    uint8_t value,
    uint8_t is_data)
{
    HAL_StatusTypeDef status;

    /* Seleccionar comando o dato */
    HAL_GPIO_WritePin(
        LCD_WRX_GPIO_Port,
        LCD_WRX_Pin,
        is_data ? GPIO_PIN_SET : GPIO_PIN_RESET
    );

    /* Seleccionar pantalla */
    HAL_GPIO_WritePin(
        LCD_CS_GPIO_Port,
        LCD_CS_Pin,
        GPIO_PIN_RESET
    );

    /* Transmitir byte */
    status = HAL_SPI_Transmit(
        &hspi5,
        &value,
        1,
        100
    );

    /* Deseleccionar pantalla */
    HAL_GPIO_WritePin(
        LCD_CS_GPIO_Port,
        LCD_CS_Pin,
        GPIO_PIN_SET
    );

    /* Dejar WRX en modo datos */
    HAL_GPIO_WritePin(
        LCD_WRX_GPIO_Port,
        LCD_WRX_Pin,
        GPIO_PIN_SET
    );

    return status;
}

/* Enviar comando */
HAL_StatusTypeDef ILI9341_WriteCommand(uint8_t command)
{
    return ILI9341_SendByte(command, 0);
}

/* Enviar dato */
HAL_StatusTypeDef ILI9341_WriteData(uint8_t data)
{
    return ILI9341_SendByte(data, 1);
}


/* Configuración de un registro ILI9341 */
typedef struct
{
    uint8_t command;
    uint8_t length;
    uint8_t data[15];
} ILI9341_RegisterConfig;

/* Envía una secuencia de registros por SPI5 */
static HAL_StatusTypeDef ILI9341_SendSequence(
    const ILI9341_RegisterConfig *sequence,
    uint32_t count)
{
    HAL_StatusTypeDef status;

    for (uint32_t i = 0; i < count; i++)
    {
        status = ILI9341_WriteCommand(
            sequence[i].command
        );

        if (status != HAL_OK)
            return status;

        for (uint32_t j = 0; j < sequence[i].length; j++)
        {
            status = ILI9341_WriteData(
                sequence[i].data[j]
            );

            if (status != HAL_OK)
                return status;
        }
    }

    return HAL_OK;
}

/* Inicialización del LCD integrado STM32F429I-DISC1 */
HAL_StatusTypeDef ILI9341_Init(void)
{
    HAL_StatusTypeDef status;

    /* Alimentación, temporización e interfaz RGB */
    static const ILI9341_RegisterConfig setup[] =
    {
        {0xCA, 3, {0xC3, 0x08, 0x50}},
        {0xCF, 3, {0x00, 0xC1, 0x30}},
        {0xED, 4, {0x64, 0x03, 0x12, 0x81}},
        {0xE8, 3, {0x85, 0x00, 0x78}},
        {0xCB, 5, {0x39, 0x2C, 0x00, 0x34, 0x02}},
        {0xF7, 1, {0x20}},
        {0xEA, 2, {0x00, 0x00}},

        /* Control de refresco y pantalla */
        {0xB1, 2, {0x00, 0x1B}},
        {0xB6, 2, {0x0A, 0xA2}},

        /* Alimentación y VCOM */
        {0xC0, 1, {0x10}},
        {0xC1, 1, {0x10}},
        {0xC5, 2, {0x45, 0x15}},
        {0xC7, 1, {0x90}},

        /* Orientación y gamma */
        {0x36, 1, {0xC8}},
        {0xF2, 1, {0x00}},

        /* Interfaz RGB desde LTDC */
        {0xB0, 1, {0xC2}},
        {0xB6, 4, {0x0A, 0xA7, 0x27, 0x04}},

        /* Columnas: 0 a 239 */
        {0x2A, 4, {0x00, 0x00, 0x00, 0xEF}},

        /* Filas: 0 a 319 */
        {0x2B, 4, {0x00, 0x00, 0x01, 0x3F}},

        /* Control de interfaz */
        {0xF6, 3, {0x01, 0x00, 0x06}},
        {0x2C, 0, {0}}
    };

    /* Corrección gamma */
    static const ILI9341_RegisterConfig gamma[] =
    {
        {0x26, 1, {0x01}},

        {0xE0, 15, {
            0x0F, 0x29, 0x24, 0x0C, 0x0E,
            0x09, 0x4E, 0x78, 0x3C, 0x09,
            0x13, 0x05, 0x17, 0x11, 0x00
        }},

        {0xE1, 15, {
            0x00, 0x16, 0x1B, 0x04, 0x11,
            0x07, 0x31, 0x33, 0x42, 0x05,
            0x0C, 0x0A, 0x28, 0x2F, 0x0F
        }}
    };

    /* Estado seguro de los pines de control */
    HAL_GPIO_WritePin(
        LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET
    );

    HAL_GPIO_WritePin(
        LCD_WRX_GPIO_Port, LCD_WRX_Pin, GPIO_PIN_SET
    );

    HAL_GPIO_WritePin(
        LCD_RDX_GPIO_Port, LCD_RDX_Pin, GPIO_PIN_SET
    );

    HAL_Delay(5);

    /* Configuración principal */
    status = ILI9341_SendSequence(
        setup, sizeof(setup) / sizeof(setup[0])
    );

    if (status != HAL_OK)
        return status;

    HAL_Delay(200);

    /* Configuración gamma */
    status = ILI9341_SendSequence(
        gamma, sizeof(gamma) / sizeof(gamma[0])
    );

    if (status != HAL_OK)
        return status;

    /* Salir del modo de suspensión */
    status = ILI9341_WriteCommand(0x11);

    if (status != HAL_OK)
        return status;

    HAL_Delay(200);

    /* Encender pantalla */
    status = ILI9341_WriteCommand(0x29);

    if (status != HAL_OK)
        return status;

    /* Preparar escritura de memoria */
    return ILI9341_WriteCommand(0x2C);
}

