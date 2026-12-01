#include "sd_spi.h"
#include "main.h"

/* SPI4 está declarado en main.c */
extern SPI_HandleTypeDef hspi4;

/* ===== CONFIGURACION ===== */

#define SD_SPI_TIMEOUT       100U
#define SD_INIT_TIMEOUT     4000U

/* ===== ESTADO INTERNO ===== */

static volatile uint8_t sd_spi_ready = 0;
volatile uint32_t sd_spi_init_stage = 0;

volatile uint32_t sd_acmd41_hal_debug = 99;
volatile uint32_t sd_acmd41_r1_debug = 255;
volatile uint32_t sd_acmd41_attempts_debug = 0;
volatile uint32_t sd_acmd41_crc_errors = 0;

static uint32_t sd_sector_count = 0;

/* ===== FUNCIONES AUXILIARES ===== */

/* Recibir un byte enviando 0xFF por MOSI */
static HAL_StatusTypeDef SD_ReadByte(uint8_t *value)
{
    if (value == NULL)
        return HAL_ERROR;

    uint8_t tx = 0xFF;

    return HAL_SPI_TransmitReceive(
        &hspi4,
        &tx,
        value,
        1,
        SD_SPI_TIMEOUT
    );
}

/* Seleccionar tarjeta */
static void SD_Select(void)
{
    HAL_GPIO_WritePin(
        SD_CS_GPIO_Port,
        SD_CS_Pin,
        GPIO_PIN_RESET
    );
}

/* Deseleccionar tarjeta */
static void SD_Deselect(void)
{
    uint8_t dummy = 0xFF;

    HAL_GPIO_WritePin(
        SD_CS_GPIO_Port,
        SD_CS_Pin,
        GPIO_PIN_SET
    );

    HAL_SPI_Transmit(
        &hspi4,
        &dummy,
        1,
        SD_SPI_TIMEOUT
    );
}

/*
 * Enviar un comando con CS ya seleccionado.
 *
 * IMPORTANTE:
 * Esta funcion no modifica CS.
 * Asi podemos enviar CMD55 y ACMD41
 * sin deseleccionar la tarjeta.
 */
static HAL_StatusTypeDef SD_SendCommand(
    uint8_t cmd,
    uint32_t arg,
    uint8_t *r1)
{
    if (r1 == NULL)
        return HAL_ERROR;

    uint8_t packet[6] = {
        (uint8_t)(0x40U | cmd),
        (uint8_t)(arg >> 24),
        (uint8_t)(arg >> 16),
        (uint8_t)(arg >> 8),
        (uint8_t)arg,
        0x01
    };

    /* CRC de comandos de inicializacion */
    if (cmd == 0U)
        packet[5] = 0x95U;
    else if (cmd == 8U)
        packet[5] = 0x87U;
    else if (cmd == 55U)
        packet[5] = 0x65U;
    else if (cmd == 41U && arg == 0x40000000UL)
        packet[5] = 0x77U;

    uint8_t dummy = 0xFF;
    uint8_t rx = 0xFF;

    *r1 = 0xFF;

    /* Reloj previo al comando */
    if (HAL_SPI_Transmit(
            &hspi4, &dummy, 1,
            SD_SPI_TIMEOUT) != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* Enviar paquete de seis bytes */
    if (HAL_SPI_Transmit(
            &hspi4, packet, 6,
            SD_SPI_TIMEOUT) != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* Esperar respuesta R1 */
    for (uint32_t i = 0; i < 20U; i++)
    {
        if (SD_ReadByte(&rx) != HAL_OK)
            return HAL_ERROR;

        if ((rx & 0x80U) == 0U)
        {
            *r1 = rx;
            return HAL_OK;
        }
    }

    return HAL_TIMEOUT;
}


/* ===== LECTURA DEL REGISTRO CSD ===== */

static HAL_StatusTypeDef SD_ReadCSD(uint8_t *csd)
{
    if (csd == NULL)
        return HAL_ERROR;

    uint8_t r1 = 0xFF;
    uint8_t rx = 0xFF;
    uint8_t token_found = 0;

    HAL_StatusTypeDef result = HAL_ERROR;

    SD_Select();

    do
    {
        /* CMD9: solicitar el registro CSD */
        if (SD_SendCommand(9, 0, &r1) != HAL_OK)
            break;

        if (r1 != 0x00U)
            break;

        /* Esperar el token de datos 0xFE */
        uint32_t start = HAL_GetTick();

        while ((HAL_GetTick() - start) < 500U)
        {
            if (SD_ReadByte(&rx) != HAL_OK)
                break;

            if (rx == 0xFEU)
            {
                token_found = 1;
                break;
            }

            if (rx != 0xFFU && rx != 0x00U)
                break;
        }

        if (!token_found)
            break;

        /* Leer los 16 bytes del CSD */
        uint32_t i;

        for (i = 0; i < 16U; i++)
        {
            if (SD_ReadByte(&csd[i]) != HAL_OK)
                break;
        }

        if (i != 16U)
            break;

        /* Consumir los dos bytes CRC16 */
        if (SD_ReadByte(&rx) != HAL_OK)
            break;

        if (SD_ReadByte(&rx) != HAL_OK)
            break;

        result = HAL_OK;

    } while (0);

    SD_Deselect();

    return result;
}


/* Cambiar velocidad solo con el bus libre y CS desactivado. */
volatile uint32_t sd_spi_active_hz = 0U;

static HAL_StatusTypeDef SD_SetPrescaler(uint32_t prescaler)
{
    uint32_t start = HAL_GetTick();
    while (__HAL_SPI_GET_FLAG(&hspi4, SPI_FLAG_BSY) == SET)
    {
        if ((HAL_GetTick() - start) > 10U)
            return HAL_TIMEOUT;
    }
    __HAL_SPI_DISABLE(&hspi4);
    MODIFY_REG(hspi4.Instance->CR1, SPI_CR1_BR, prescaler);
    hspi4.Init.BaudRatePrescaler = prescaler;
    __HAL_SPI_ENABLE(&hspi4);
    sd_spi_active_hz = HAL_RCC_GetPCLK2Freq() / (2U << (prescaler >> SPI_CR1_BR_Pos));
    return HAL_OK;
}

volatile uint32_t sd_spi_fallback_count = 0U;
volatile uint32_t sd_spi_multi_failed = 0U;

/* ===== INICIALIZACION MICROSD ===== */

HAL_StatusTypeDef SD_SPI_Init(void)
{
    uint8_t r1 = 0xFF;
    uint8_t dummy[10];

    sd_spi_ready = 0;
    sd_spi_init_stage = 0;
    sd_acmd41_crc_errors = 0;
    sd_sector_count = 0;

    sd_spi_fallback_count = 0U;
    sd_spi_multi_failed = 0U;
    HAL_GPIO_WritePin(SD_CS_GPIO_Port, SD_CS_Pin, GPIO_PIN_SET);
    if (SD_SetPrescaler(SPI_BAUDRATEPRESCALER_256) != HAL_OK)
        return HAL_ERROR;

    /* 1. Enviar 80 pulsos con CS en HIGH */
    SD_Deselect();

    HAL_Delay(2);

    for (uint32_t i = 0; i < 10U; i++)
        dummy[i] = 0xFF;

    if (HAL_SPI_Transmit(
            &hspi4, dummy, 10,
            SD_SPI_TIMEOUT) != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* 2. CMD0 */
    sd_spi_init_stage = 1;
    SD_Select();

    HAL_StatusTypeDef status =
        SD_SendCommand(0, 0, &r1);

    SD_Deselect();

    if (status != HAL_OK || r1 != 0x01U)
        return HAL_ERROR;

    /* 3. CMD8 */
    sd_spi_init_stage = 2;
    SD_Select();

    status = SD_SendCommand(
        8, 0x000001AAUL, &r1
    );

    if (status != HAL_OK || r1 != 0x01U)
    {
        SD_Deselect();
        return HAL_ERROR;
    }

    uint32_t r7 = 0;
    uint8_t rx = 0xFF;

    for (uint32_t i = 0; i < 4U; i++)
    {
        if (SD_ReadByte(&rx) != HAL_OK)
        {
            SD_Deselect();
            return HAL_ERROR;
        }

        r7 = (r7 << 8) | rx;
    }

    SD_Deselect();

    if (r7 != 0x000001AAUL)
        return HAL_ERROR;

    /* 4. CMD55 + ACMD41 */
    uint32_t start = HAL_GetTick();
    uint32_t attempts = 0;
    uint8_t initialized = 0;

    while ((HAL_GetTick() - start) < SD_INIT_TIMEOUT)
    {
        attempts++;

        sd_spi_init_stage = 3;

        SD_Select();

        /* CMD55 */
        status = SD_SendCommand(55, 0, &r1);

        if (status != HAL_OK ||
            (r1 != 0x01U && r1 != 0x00U))
        {
            SD_Deselect();
            return HAL_ERROR;
        }

        /*
         * ACMD41 con HCS = 1.
         * CS permanece en LOW.
         */


        sd_spi_init_stage = 4;

        status = SD_SendCommand(
            41, 0x40000000UL, &r1
        );

        /* Guardar resultados de ACMD41 */
        sd_acmd41_hal_debug = (uint32_t)status;
        sd_acmd41_r1_debug = (uint32_t)r1;
        sd_acmd41_attempts_debug = attempts;

        SD_Deselect();


        if (status != HAL_OK)
            return HAL_ERROR;

        if (r1 == 0x00U)
        {
            initialized = 1;
            break;
        }


        /* Si hubo un error de CRC, registrar y reintentar */
        if ((r1 & 0x08U) != 0U)
        {
            sd_acmd41_crc_errors++;
            HAL_Delay(10);
            continue;
        }

        /* Rechazar otras respuestas inesperadas */
        if (r1 != 0x01U && r1 != 0x03U)
        {
            return HAL_ERROR;
        }


        if (attempts == 1U)
            HAL_Delay(1200);
        else
            HAL_Delay(10);
    }

    if (!initialized)
        return HAL_TIMEOUT;

    /* 5. CMD58: leer registro OCR */
    sd_spi_init_stage = 5;
    SD_Select();

    status = SD_SendCommand(58, 0, &r1);

    if (status != HAL_OK || r1 != 0x00U)
    {
        SD_Deselect();
        return HAL_ERROR;
    }

    uint32_t ocr = 0;

    for (uint32_t i = 0; i < 4U; i++)
    {
        if (SD_ReadByte(&rx) != HAL_OK)
        {
            SD_Deselect();
            return HAL_ERROR;
        }

        ocr = (ocr << 8) | rx;
    }

    SD_Deselect();

    /*
     * Exigimos una SDHC/SDXC inicializada:
     * Bit 31 = Power Up Status
     * Bit 30 = CCS
     */

    /* Comprobar que la tarjeta es SDHC/SDXC */
    if ((ocr & 0xC0000000UL) != 0xC0000000UL)
        return HAL_ERROR;

    /* ===== LEER CSD ===== */

    uint8_t csd[16] = {0};

    sd_spi_init_stage = 6;

    if (SD_ReadCSD(csd) != HAL_OK)
        return HAL_ERROR;

    /* Solo admitimos CSD version 2 */
    uint8_t csd_structure = (csd[0] >> 6) & 0x03U;

    sd_spi_init_stage = 7;

    if (csd_structure != 1U)
        return HAL_ERROR;

    /* Extraer C_SIZE: 22 bits */
    uint32_t c_size =
        ((uint32_t)(csd[7] & 0x3FU) << 16) |
        ((uint32_t)csd[8] << 8) |
        (uint32_t)csd[9];

    /* Calcular capacidad en sectores de 512 bytes */
    uint64_t sectors = ((uint64_t)c_size + 1U) * 1024U;

    /* Nuestra interfaz utiliza un contador de 32 bits */
    if (sectors == 0U || sectors > UINT32_MAX)
        return HAL_ERROR;

    sd_sector_count = (uint32_t)sectors;


    /* PCLK2=32 MHz (16 MHz if PLL fallback): 16/8 MHz after init. */
    if (SD_SetPrescaler(SPI_BAUDRATEPRESCALER_2) != HAL_OK)
        return HAL_ERROR;

    /* Inicializacion completada */
    sd_spi_init_stage = 8;

    sd_spi_ready = 1;

    return HAL_OK;

}

/* Consultar estado de la tarjeta */
uint8_t SD_SPI_IsReady(void)
{
    return sd_spi_ready;
}

uint32_t SD_SPI_GetSectorCount(void)
{
    if (!sd_spi_ready)
        return 0U;

    return sd_sector_count;
}


/* ===== LECTURA DE SECTORES MICROSD ===== */

static HAL_StatusTypeDef SD_ReceiveBlock(uint8_t *buffer)
{
    uint8_t rx=0xFF, token_found=0U;
    uint16_t crc_received=0U, crc_calculated=0U;
    HAL_StatusTypeDef result=HAL_ERROR;
    do
    {
        /* Esperar token de datos 0xFE */
        uint32_t start = HAL_GetTick();

        result = HAL_TIMEOUT;

        while ((HAL_GetTick() - start) < 500U)
        {
            rx = 0xFF;

            if (SD_ReadByte(&rx) != HAL_OK)
            {
                result = HAL_ERROR;
                break;
            }

            if (rx == 0xFEU)
            {
                token_found = 1U;
                break;
            }

            /* Respuesta de error inesperada */
            if (rx != 0xFFU && rx != 0x00U)
            {
                result = HAL_ERROR;
                break;
            }
        }

        if (!token_found)
            break;

        /* Leer los 512 bytes */
        result = HAL_ERROR;


        /* Leer los 512 bytes en una sola transferencia SPI */

        /* Buffer permanente para enviar 0xFF */
        static uint8_t dummy_tx[SD_SPI_BLOCK_SIZE];
        static uint8_t dummy_initialized = 0U;

        /* Preparar los bytes de relleno una sola vez */
        if (!dummy_initialized)
        {
            for (uint32_t i = 0U; i < SD_SPI_BLOCK_SIZE; i++)
            {
                dummy_tx[i] = 0xFFU;
            }

            dummy_initialized = 1U;
        }

        /* Recibir el sector completo */
        if (HAL_SPI_TransmitReceive(
                &hspi4,
                dummy_tx,
                buffer,
                SD_SPI_BLOCK_SIZE,
                250U) != HAL_OK)
        {
            break;
        }


        /* Leer los dos bytes CRC16 */
        uint8_t crc_high = 0;
        uint8_t crc_low = 0;

        if (SD_ReadByte(&crc_high) != HAL_OK)
            break;

        if (SD_ReadByte(&crc_low) != HAL_OK)
            break;

        crc_received =
            ((uint16_t)crc_high << 8) | crc_low;

        /* CRC16-CCITT (0x1021), dos pasos por byte. */
        static const uint16_t crc16_table[16] = {
            0x0000U, 0x1021U, 0x2042U, 0x3063U,
            0x4084U, 0x50A5U, 0x60C6U, 0x70E7U,
            0x8108U, 0x9129U, 0xA14AU, 0xB16BU,
            0xC18CU, 0xD1ADU, 0xE1CEU, 0xF1EFU
        };
        crc_calculated = 0U;
        for (uint32_t j = 0U; j < SD_SPI_BLOCK_SIZE; ++j)
        {
            uint8_t data = buffer[j];
            crc_calculated = (uint16_t)((crc_calculated << 4U) ^
                crc16_table[((crc_calculated >> 12U) ^ (data >> 4U)) & 0x0FU]);
            crc_calculated = (uint16_t)((crc_calculated << 4U) ^
                crc16_table[((crc_calculated >> 12U) ^ data) & 0x0FU]);
        }

        /* Comprobar integridad */
        if (crc_received != crc_calculated)
            break;

        result = HAL_OK;

    } while (0);
    return result;
}
static HAL_StatusTypeDef SD_ReadBlockOnce(uint32_t sector,uint8_t *buffer)
{
    if (!buffer || !sd_spi_ready || sector>=sd_sector_count) return HAL_ERROR;
    uint8_t r1=0xFF; HAL_StatusTypeDef result=HAL_ERROR;
    SD_Select();
    if (SD_SendCommand(17U,sector,&r1)==HAL_OK && r1==0U) result=SD_ReceiveBlock(buffer);
    SD_Deselect(); return result;
}

/* Reintentar el mismo sector bajando la frecuencia: 16/8/4/2/1/0.5/0.25 MHz nominal.
 * Mantener el ultimo divisor estable durante esta inicializacion. */
HAL_StatusTypeDef SD_SPI_ReadBlock(uint32_t sector, uint8_t *buffer)
{
    if (buffer == NULL || !sd_spi_ready || sector >= sd_sector_count)
        return HAL_ERROR;
    static const uint32_t speeds[] = {
        SPI_BAUDRATEPRESCALER_2, SPI_BAUDRATEPRESCALER_4,
        SPI_BAUDRATEPRESCALER_8, SPI_BAUDRATEPRESCALER_16,
        SPI_BAUDRATEPRESCALER_32, SPI_BAUDRATEPRESCALER_64, SPI_BAUDRATEPRESCALER_128
    };
    HAL_StatusTypeDef result = SD_ReadBlockOnce(sector, buffer);
    for (uint32_t i = 0U; result != HAL_OK && i + 1U < sizeof(speeds)/sizeof(speeds[0]); ++i)
    {
        if (hspi4.Init.BaudRatePrescaler != speeds[i])
            continue;
        if (SD_SetPrescaler(speeds[i + 1U]) != HAL_OK)
            break;
        ++sd_spi_fallback_count;
        result = SD_ReadBlockOnce(sector, buffer);
    }
    return result;
}

/* CMD12 has one stuff byte before R1. No normal command pre-clock: card
 * is still sending blocks; CS stays low until stop and busy release. */
static HAL_StatusTypeDef SD_StopMulti(void)
{
    uint8_t packet[6]={0x4CU,0U,0U,0U,0U,0x61U};
    uint8_t rx=0xFFU;
    if (HAL_SPI_Transmit(&hspi4,packet,6U,SD_SPI_TIMEOUT)!=HAL_OK || SD_ReadByte(&rx)!=HAL_OK)
        return HAL_ERROR;
    uint32_t i;
    for (i=0;i<20U;++i)
    {
        if (SD_ReadByte(&rx)!=HAL_OK) return HAL_ERROR;
        if (!(rx&0x80U)) break;
    }
    if (i==20U || rx!=0U) return HAL_ERROR;
    uint32_t start=HAL_GetTick();
    do {
        if (SD_ReadByte(&rx)!=HAL_OK) return HAL_ERROR;
        if (rx==0xFFU) return HAL_OK;
    } while (HAL_GetTick()-start<500U);
    return HAL_TIMEOUT;
}
HAL_StatusTypeDef SD_SPI_ReadBlocks(uint32_t sector,uint8_t *buffer,uint32_t count)
{
    if (!buffer || !sd_spi_ready || !count || count>128U || sector>=sd_sector_count || count>sd_sector_count-sector)
        return HAL_ERROR;
    if (count>1U && !sd_spi_multi_failed)
    {
        uint8_t r1=0xFFU;
        HAL_StatusTypeDef result=HAL_ERROR;
        SD_Select();
        if (SD_SendCommand(18U,sector,&r1)==HAL_OK && r1==0U)
        {
            result=HAL_OK;
            for (uint32_t i=0U;i<count;++i)
                if (SD_ReceiveBlock(buffer+i*SD_SPI_BLOCK_SIZE)!=HAL_OK) { result=HAL_ERROR; break; }
        }
        /* Even on command timeout, CMD18 might have been accepted. */
        HAL_StatusTypeDef stop=SD_StopMulti();
        SD_Deselect();
        if (result==HAL_OK && stop==HAL_OK) return HAL_OK;
        sd_spi_multi_failed=1U;
        if (stop!=HAL_OK)
        {
            uint32_t previous=sd_spi_fallback_count;
            if (SD_SPI_Init()!=HAL_OK) { sd_spi_multi_failed=1U; return HAL_ERROR; }
            sd_spi_multi_failed=1U; sd_spi_fallback_count=previous;
        }
        /* Retry entire request from first LBA, overwrite any partial data. */
    }
    for (uint32_t i=0U;i<count;++i)
        if (SD_SPI_ReadBlock(sector+i,buffer+i*SD_SPI_BLOCK_SIZE)!=HAL_OK) return HAL_ERROR;
    return HAL_OK;
}
