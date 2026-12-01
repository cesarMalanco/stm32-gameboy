
#include "stmpe811.h"
extern I2C_HandleTypeDef hi2c3;

volatile uint16_t touch_raw_x_debug = 0;
volatile uint16_t touch_raw_y_debug = 0;

volatile int32_t touch_px_debug = 0;
volatile int32_t touch_py_debug = 0;

/* Escribir un registro por I2C3 */
static HAL_StatusTypeDef Touch_WriteReg(
    uint8_t reg,
    uint8_t value)
{
    return HAL_I2C_Mem_Write(
        &hi2c3,
        STMPE811_I2C_ADDRESS,
        reg,
        I2C_MEMADD_SIZE_8BIT,
        &value,
        1,
        100
    );
}

/* Leer un registro por I2C3 */
static HAL_StatusTypeDef Touch_ReadReg(
    uint8_t reg,
    uint8_t *value)
{
    return HAL_I2C_Mem_Read(
        &hi2c3,
        STMPE811_I2C_ADDRESS,
        reg,
        I2C_MEMADD_SIZE_8BIT,
        value,
        1,
        100
    );
}

/* Reset FIFO without changing calibration or acquisition settings. */
HAL_StatusTypeDef STMPE811_FlushFIFO(void)
{
    if (Touch_WriteReg(0x4B, 0x01) != HAL_OK) return HAL_ERROR;
    return Touch_WriteReg(0x4B, 0x00);
}

/* Called only during an observed release. Avoid resetting an empty FIFO
   on every poll, and recheck contact before discarding old samples. */
HAL_StatusTypeDef STMPE811_ClearIdleFIFO(void)
{
    uint8_t size=0U, touched=0U;
    if (Touch_ReadReg(0x4C,&size)!=HAL_OK) return HAL_ERROR;
    if (size==0U) return HAL_OK;
    if (STMPE811_IsTouched(&touched)!=HAL_OK) return HAL_ERROR;
    if (touched) return HAL_OK; /* New contact: preserve its first sample. */
    return STMPE811_FlushFIFO();
}

/* Inicializar el controlador táctil */
HAL_StatusTypeDef STMPE811_Init(void)
{
    uint8_t value;

    /* 1. Reinicio por software */
    if (Touch_WriteReg(0x03, 0x02) != HAL_OK)
        return HAL_ERROR;

    HAL_Delay(10);

    if (Touch_WriteReg(0x03, 0x00) != HAL_OK)
        return HAL_ERROR;

    HAL_Delay(2);

    /* 2. Asignar pines táctiles a función alternativa */
    if (Touch_ReadReg(0x17, &value) != HAL_OK)
        return HAL_ERROR;

    value &= (uint8_t)~0xF0U;

    if (Touch_WriteReg(0x17, value) != HAL_OK)
        return HAL_ERROR;

    /* 3. Habilitar funciones IO, ADC y Touch */
    if (Touch_ReadReg(0x04, &value) != HAL_OK)
        return HAL_ERROR;

    value &= (uint8_t)~0x07U;

    if (Touch_WriteReg(0x04, value) != HAL_OK)
        return HAL_ERROR;

    /* 4. Configurar ADC interno */
    if (Touch_WriteReg(0x20, 0x48) != HAL_OK)
        return HAL_ERROR;

    if (Touch_WriteReg(0x21, 0x01) != HAL_OK)
        return HAL_ERROR;

    /* 5. Configurar adquisición táctil */
    if (Touch_WriteReg(0x41, 0x9A) != HAL_OK)
        return HAL_ERROR;

    /* 6. Umbral de FIFO: una muestra */
    if (Touch_WriteReg(0x4A, 0x01) != HAL_OK)
        return HAL_ERROR;

    /* 7. Vaciar FIFO */
    if (Touch_WriteReg(0x4B, 0x01) != HAL_OK)
        return HAL_ERROR;

    if (Touch_WriteReg(0x4B, 0x00) != HAL_OK)
        return HAL_ERROR;

    /* 8. Configurar precisión y corriente */
    if (Touch_WriteReg(0x56, 0x01) != HAL_OK)
        return HAL_ERROR;

    if (Touch_WriteReg(0x58, 0x01) != HAL_OK)
        return HAL_ERROR;

    /* 9. Activar el controlador táctil */
    if (Touch_WriteReg(0x40, 0x03) != HAL_OK)
        return HAL_ERROR;

    return HAL_OK;
}


/* Detectar si la pantalla está siendo tocada */
HAL_StatusTypeDef STMPE811_IsTouched(uint8_t *touched)
{
    uint8_t control = 0;

    if (touched == NULL)
        return HAL_ERROR;

    if (Touch_ReadReg(0x40, &control) != HAL_OK)
        return HAL_ERROR;

    /* Bit 7: estado de detección táctil */
    *touched = (control & 0x80U) ? 1U : 0U;

    return HAL_OK;
}


/* Leer coordenadas táctiles sin calibrar */
HAL_StatusTypeDef STMPE811_ReadRaw(
    uint16_t *x,
    uint16_t *y,
    uint8_t *valid)
{
    uint8_t touched = 0;
    uint8_t fifo_size = 0;
    uint8_t data[3] = {0}; /* TSC_CTRL=0x03: XY, no Z */

    if (x == NULL || y == NULL || valid == NULL)
        return HAL_ERROR;

    *valid = 0;

    /* Comprobar si existe una pulsación */
    if (STMPE811_IsTouched(&touched) != HAL_OK)
        return HAL_ERROR;

    if (!touched)
        return HAL_OK;

    /* Verificar que haya muestras disponibles */
    if (Touch_ReadReg(0x4C, &fifo_size) != HAL_OK)
        return HAL_ERROR;

    if (fifo_size == 0)
        return HAL_OK;

    /* Leer una muestra XY de tres bytes desde la FIFO (modo 001). */
    if (HAL_I2C_Mem_Read(
            &hi2c3,
            STMPE811_I2C_ADDRESS,
            0xD7,
            I2C_MEMADD_SIZE_8BIT,
            data,
            sizeof(data),
            100) != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* Decodificar coordenadas de 12 bits */
    *x = ((uint16_t)data[0] << 4)
       | (data[1] >> 4);

    *y = ((uint16_t)(data[1] & 0x0F) << 8)
       | data[2];

    touch_raw_x_debug = *x;
    touch_raw_y_debug = *y;

    /* Consume XY sample and discard accumulated samples. */
    if (STMPE811_FlushFIFO() != HAL_OK) return HAL_ERROR;

    *valid = 1;
    return HAL_OK;
}


/* Calibración obtenida de las cuatro esquinas */
#define TOUCH_X_LEFT     3327
#define TOUCH_X_RIGHT     714
#define TOUCH_Y_TOP      3272
#define TOUCH_Y_BOTTOM    592

HAL_StatusTypeDef STMPE811_ReadPixel(
    uint16_t *x,
    uint16_t *y,
    uint8_t *valid)
{
    uint16_t raw_x = 0;
    uint16_t raw_y = 0;
    uint8_t raw_valid = 0;

    if (x == NULL || y == NULL || valid == NULL)
        return HAL_ERROR;

    *valid = 0;

    HAL_StatusTypeDef status =
        STMPE811_ReadRaw(&raw_x, &raw_y, &raw_valid);

    if (status != HAL_OK)
        return status;

    if (!raw_valid)
        return HAL_OK;

    /* Calibración lineal con ambos ejes invertidos */
    int32_t px = 20 +
        ((TOUCH_X_LEFT - (int32_t)raw_x) * 200) /
        (TOUCH_X_LEFT - TOUCH_X_RIGHT);

    int32_t py = 20 +
        ((TOUCH_Y_TOP - (int32_t)raw_y) * 280) /
        (TOUCH_Y_TOP - TOUCH_Y_BOTTOM);

    touch_px_debug = px;
        touch_py_debug = py;

    /* Limitar a los bordes de la pantalla */
    if (px < 0) px = 0;
    if (px > 239) px = 239;

    if (py < 0) py = 0;
    if (py > 319) py = 319;


    *x = (uint16_t)px;
    *y = (uint16_t)py;
    *valid = 1;

    return HAL_OK;
}



