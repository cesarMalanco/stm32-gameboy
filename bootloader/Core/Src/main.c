/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "fatfs.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "game_protocol.h"
#include "boot_visual.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define GAME_FLASH_START 0x08100000U
#define GAME_FLASH_END   0x08200000U
#define GAME_FLASH_SIZE  (GAME_FLASH_END - GAME_FLASH_START)

#define GAME_FIRST_SECTOR FLASH_SECTOR_12
#define GAME_LAST_SECTOR  FLASH_SECTOR_23

/* Cyber Virus */
#define GAME01_EXPECTED_CRC32 0x58D3D3B5U
#define GAME01_EXPECTED_SIZE 967516U

/* Beat Rush */
#define GAME02_EXPECTED_CRC32  0x54E9945BU
#define GAME02_EXPECTED_SIZE   524872U
#define GAME_BEAT_RUSH_FILE "0:/GAMES/GAME02.BIN"


/* Nuevos juegos: cada uno conserva su instalador independiente. */
#include "game06_verified.h"
#define GAME03_EXPECTED_CRC32 0x65ADDA0FU
#define GAME03_EXPECTED_SIZE 519020U
#define GAME03_EXPECTED_SECTORS 8U
#define GAME03_FILE "0:/GAMES/GAME03.BIN"
#define GAME04_EXPECTED_CRC32 0xB5DC2FB9U
#define GAME04_EXPECTED_SIZE 666372U
#define GAME04_EXPECTED_SECTORS 10U
#define GAME04_FILE "0:/GAMES/GAME04.BIN"
#define GAME05_EXPECTED_CRC32 0x73CE73D1U
#define GAME05_EXPECTED_SIZE 709948U
#define GAME05_EXPECTED_SECTORS 10U
#define GAME05_FILE "0:/GAMES/GAME05.BIN"
#define GAME06_FILE "0:/GAMES/GAME06.BIN"
#define GAME07_EXPECTED_CRC32 0x61216D1DU
#define GAME07_EXPECTED_SIZE 685864U
#define GAME07_EXPECTED_SECTORS 10U
#define GAME07_FILE "0:/GAMES/GAME07.BIN"
#define GAME08_EXPECTED_CRC32 0xE828060BU
#define GAME08_EXPECTED_SIZE 518996U
#define GAME08_EXPECTED_SECTORS 8U
#define GAME08_FILE "0:/GAMES/GAME08.BIN"
#define GAME09_EXPECTED_CRC32 0xC5D013D0U
#define GAME09_EXPECTED_SIZE 523076U
#define GAME09_EXPECTED_SECTORS 8U
#define GAME09_FILE "0:/GAMES/GAME09.BIN"
#define GAME10_EXPECTED_CRC32 0x550A2FF4U
#define GAME10_EXPECTED_SIZE 529844U
#define GAME10_EXPECTED_SECTORS 9U
#define GAME10_FILE "0:/GAMES/GAME10.BIN"

#define GAME_INSTALL_ENABLED 1U


/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
SPI_HandleTypeDef hspi4;

/* USER CODE BEGIN PV */
volatile uint32_t boot_sd_status = 0;
volatile uint32_t boot_requested_game = GAME_NONE;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI4_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

#define MENU_START_ADDRESS 0x08020000U
#define MENU_END_ADDRESS   0x08100000U

void Boot_JumpToMenu(void)
{
    /* Leer los vectores iniciales del menu */
    uint32_t app_stack =
        *(volatile uint32_t *)MENU_START_ADDRESS;

    uint32_t app_reset =
        *(volatile uint32_t *)(MENU_START_ADDRESS + 4U);

    /* Validar stack dentro de SRAM interna */
    if (app_stack < 0x20000000U ||
        app_stack > 0x20030000U ||
        (app_stack & 0x7U) != 0U)
    {
        return;
    }

    /* Validar Reset_Handler dentro del menu y en modo Thumb */
    uint32_t reset_address = app_reset & ~1U;

    if ((app_reset & 1U) == 0U ||
        reset_address < MENU_START_ADDRESS ||
        reset_address >= MENU_END_ADDRESS)
    {
        return;
    }

    BootVisual_Stop();
    /* Desactivar interrupciones */
    __disable_irq();

    /* Restaurar perifericos y relojes */
    HAL_RCC_DeInit();
    HAL_DeInit();

    /* Desactivar SysTick */
    SysTick->CTRL = 0U;
    SysTick->LOAD = 0U;
    SysTick->VAL = 0U;

    /* Deshabilitar y limpiar interrupciones pendientes */
    for (uint32_t i = 0; i < 8U; i++)
    {
        NVIC->ICER[i] = 0xFFFFFFFFU;
        NVIC->ICPR[i] = 0xFFFFFFFFU;
    }

    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk |
                SCB_ICSR_PENDSVCLR_Msk;

    /* Apuntar a la tabla de vectores del menu */
    SCB->VTOR = MENU_START_ADDRESS;

    __DSB();
    __ISB();

    /* Cambiar MSP y saltar sin regresar a esta funcion */
    __asm volatile (
        "msr msp, %0 \n"
        "bx %1      \n"
        :
        : "r" (app_stack), "r" (app_reset)
        : "memory"
    );

    __builtin_unreachable();
}


static void Boot_JumpToGame(void)
{
    /* Leer los vectores de arranque del videojuego */
    uint32_t game_stack =
        *(volatile uint32_t *)GAME_FLASH_START;

    uint32_t game_reset =
        *(volatile uint32_t *)(GAME_FLASH_START + 4U);

    /* Validar el puntero de pila */
    if (game_stack < 0x20000000U ||
        game_stack > 0x20030000U ||
        (game_stack & 0x7U) != 0U)
    {
        return;
    }

    /* Validar Reset_Handler y modo Thumb */
    uint32_t reset_address = game_reset & ~1U;

    if ((game_reset & 1U) == 0U ||
        reset_address < GAME_FLASH_START ||
        reset_address >= GAME_FLASH_END)
    {
        return;
    }

    BootVisual_Stop();
    /* Desactivar interrupciones */
    __disable_irq();

    /* Restaurar perifericos y relojes */
    HAL_RCC_DeInit();
    HAL_DeInit();

    /* Desactivar SysTick */
    SysTick->CTRL = 0U;
    SysTick->LOAD = 0U;
    SysTick->VAL = 0U;

    /* Limpiar interrupciones pendientes */
    for (uint32_t i = 0U; i < 8U; i++)
    {
        NVIC->ICER[i] = 0xFFFFFFFFU;
        NVIC->ICPR[i] = 0xFFFFFFFFU;
    }

    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk |
                SCB_ICSR_PENDSVCLR_Msk;

    /* Apuntar a la tabla de vectores del videojuego */
    SCB->VTOR = GAME_FLASH_START;

    __DSB();
    __ISB();

    /* Restaurar MSP y ejecutar el videojuego */
    __asm volatile (
        "msr msp, %0 \n"
        "bx %1      \n"
        :
        : "r" (game_stack), "r" (game_reset)
        : "memory"
    );

    __builtin_unreachable();
}


static uint32_t Boot_ReadGameRequest(void)
{
    /* Habilitar el reloj del controlador de energia */
    __HAL_RCC_PWR_CLK_ENABLE();

    /* Permitir escritura en los registros de respaldo */
    PWR->CR |= PWR_CR_DBP;
    (void)PWR->CR;

    /* Leer la solicitud almacenada */
    uint32_t magic = RTC->BKP0R;
    uint32_t requested = RTC->BKP1R;

    /* Borrar la solicitud para no repetirla */
    RTC->BKP0R = 0U;
    RTC->BKP1R = 0U;

    /* Verificar identificador y numero de juego */
    if (magic == GAME_REQUEST_MAGIC &&
        requested >= GAME_01 &&
        requested <= GAME_10)
    {
        return requested;
    }

    return GAME_NONE;
}


/* V3: diagnostico de la ultima solicitud; tiempos en milisegundos.
 * 0xFFFFFFFF significa etapa no ejecutada. No modificar BKP0..9. */
extern volatile uint32_t sd_spi_fallback_count;
extern volatile uint32_t sd_spi_active_hz;
/* Temporary validated image, never used across reset. Bank2, 1 MiB scratch. */
#define BOOT_RAM_BASE 0xD0100000U
#define BOOT_RAM_WORDS (GAME_FLASH_SIZE / 4U)
static uint32_t boot_ram_size;
static uint8_t boot_ram_ready;
static uint32_t boot_profile_flags;
static SDRAM_HandleTypeDef boot_sdram;
#define BOOT_RAM_USED (1U << 16)
#define BOOT_RAM_FALLBACK (1U << 17)
#define BOOT_MULTI_FALLBACK (1U << 18)
#define BOOT_CLOCK_FALLBACK (1U << 19)

/* Start HSI/PLL only for SD installation; fast path remains V3. */
static void Boot_InstallClock(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    osc.PLL.PLLM = 8U;
    osc.PLL.PLLN = 192U;
    osc.PLL.PLLP = RCC_PLLP_DIV6;
    osc.PLL.PLLQ = 8U;
    clk.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2;
    clk.APB2CLKDivider = RCC_HCLK_DIV2;
    if (HAL_RCC_OscConfig(&osc) == HAL_OK &&
        HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) == HAL_OK)
        return;
    /* Explicitly restore HSI + original bus dividers on clock setup failure. */
    boot_profile_flags |= BOOT_CLOCK_FALLBACK;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    clk.APB1CLKDivider = RCC_HCLK_DIV1;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_0) != HAL_OK)
        NVIC_SystemReset();
}

static void Boot_RAMGPIO(void)
{
    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOB_CLK_ENABLE(); __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE(); __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE(); __HAL_RCC_GPIOG_CLK_ENABLE();
    __HAL_RCC_FMC_CLK_ENABLE();
    g.Mode = GPIO_MODE_AF_PP; g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH; g.Alternate = GPIO_AF12_FMC;
    g.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
    HAL_GPIO_Init(GPIOF, &g);
    g.Pin = GPIO_PIN_0; HAL_GPIO_Init(GPIOC, &g);
    g.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_8|GPIO_PIN_15;
    HAL_GPIO_Init(GPIOG, &g);
    g.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_7|GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
    HAL_GPIO_Init(GPIOE, &g);
    g.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_14|GPIO_PIN_15;
    HAL_GPIO_Init(GPIOD, &g);
    g.Pin = GPIO_PIN_5|GPIO_PIN_6; HAL_GPIO_Init(GPIOB, &g);
}
static uint8_t Boot_RAMInit(void)
{
    FMC_SDRAM_TimingTypeDef t = {0};
    FMC_SDRAM_CommandTypeDef cmd = {0};
    Boot_RAMGPIO();
    boot_sdram.Instance = FMC_SDRAM_DEVICE;
    boot_sdram.Init.SDBank = FMC_SDRAM_BANK2;
    boot_sdram.Init.ColumnBitsNumber = FMC_SDRAM_COLUMN_BITS_NUM_8;
    boot_sdram.Init.RowBitsNumber = FMC_SDRAM_ROW_BITS_NUM_12;
    boot_sdram.Init.MemoryDataWidth = FMC_SDRAM_MEM_BUS_WIDTH_16;
    boot_sdram.Init.InternalBankNumber = FMC_SDRAM_INTERN_BANKS_NUM_4;
    boot_sdram.Init.CASLatency = FMC_SDRAM_CAS_LATENCY_3;
    boot_sdram.Init.WriteProtection = FMC_SDRAM_WRITE_PROTECTION_DISABLE;
    boot_sdram.Init.SDClockPeriod = FMC_SDRAM_CLOCK_PERIOD_2;
    boot_sdram.Init.ReadBurst = FMC_SDRAM_RBURST_DISABLE;
    boot_sdram.Init.ReadPipeDelay = FMC_SDRAM_RPIPE_DELAY_1;
    /* Same conservative cycle counts as the working menu (84 MHz SDCLK). */
    t.LoadToActiveDelay=2; t.ExitSelfRefreshDelay=7; t.SelfRefreshTime=4;
    t.RowCycleDelay=7; t.WriteRecoveryTime=3; t.RPDelay=2; t.RCDDelay=2;
    if (HAL_SDRAM_Init(&boot_sdram, &t) != HAL_OK) return 0U;
    cmd.CommandTarget=FMC_SDRAM_CMD_TARGET_BANK2; cmd.AutoRefreshNumber=1;
    cmd.CommandMode=FMC_SDRAM_CMD_CLK_ENABLE;
    if (FMC_SDRAM_SendCommand(boot_sdram.Instance,&cmd,100U)!=HAL_OK) return 0U;
    HAL_Delay(1);
    cmd.CommandMode=FMC_SDRAM_CMD_PALL;
    if (FMC_SDRAM_SendCommand(boot_sdram.Instance,&cmd,100U)!=HAL_OK) return 0U;
    cmd.CommandMode=FMC_SDRAM_CMD_AUTOREFRESH_MODE; cmd.AutoRefreshNumber=4;
    if (FMC_SDRAM_SendCommand(boot_sdram.Instance,&cmd,100U)!=HAL_OK) return 0U;
    cmd.CommandMode=FMC_SDRAM_CMD_LOAD_MODE; cmd.AutoRefreshNumber=1; cmd.ModeRegisterDefinition=0x0230U;
    if (FMC_SDRAM_SendCommand(boot_sdram.Instance,&cmd,100U)!=HAL_OK) return 0U;
    /* 4096 rows per 64 ms. SDCLK=HCLK/2, minus 20 cycles margin. */
    uint32_t refresh = (HAL_RCC_GetHCLKFreq()/2U)/64000U - 20U;
    if (HAL_SDRAM_ProgramRefreshRate(&boot_sdram,refresh)!=HAL_OK) return 0U;
    volatile uint32_t *ram=(volatile uint32_t *)BOOT_RAM_BASE;
    /* Write/read distinct address-dependent patterns; verify full scratch. */
    for (uint32_t i=0;i<BOOT_RAM_WORDS;++i) ram[i]=0xA55A1234U ^ (i*0x9E3779B9U);
    __DSB(); HAL_Delay(2);
    for (uint32_t i=0;i<BOOT_RAM_WORDS;++i) if (ram[i]!=(0xA55A1234U ^ (i*0x9E3779B9U))) return 0U;
    return 1U;
}

static uint32_t boot_flash_crc_calls;
extern volatile uint32_t sd_spi_multi_failed;
static void Boot_ProfileStart(uint32_t game)
{
    RTC->BKP10R = 0x42563431U; /* BV41 */
    RTC->BKP11R = game;
    RTC->BKP12R = RTC->BKP13R = RTC->BKP14R = RTC->BKP15R =
    RTC->BKP16R = RTC->BKP17R = 0xFFFFFFFFU;
    RTC->BKP18R = RTC->BKP19R = 0U;
    boot_flash_crc_calls = 0U;
    boot_profile_flags = 0U;
    boot_ram_size = 0U;
}
static void Boot_ProfileSD(void)
{
    RTC->BKP18R = sd_spi_active_hz;
    RTC->BKP19R = (sd_spi_fallback_count & 0xFFFFU) | boot_profile_flags |
        (sd_spi_multi_failed ? BOOT_MULTI_FALLBACK : 0U);
}
static FRESULT Boot_Mount(void)
{
    uint32_t start = HAL_GetTick();
    Boot_InstallClock();
    uint32_t clock_ms = HAL_GetTick() - start;
    boot_ram_ready = Boot_RAMInit();
    if (boot_ram_ready) BootVisual_Start(boot_requested_game);
    start = HAL_GetTick();
    FRESULT result = f_mount(&USERFatFS, USERPath, 1);
    RTC->BKP13R = clock_ms + HAL_GetTick() - start;
    if (result == FR_OK) BootVisual_Update(10U,"LEYENDO DATOS");
    Boot_ProfileSD();
    return result;
}

static uint32_t Boot_CalculateGameSectors(uint32_t game_size)
{
    /* Validar el tamaño */
    if (game_size == 0U || game_size > GAME_FLASH_SIZE)
    {
        return 0U;
    }

    /*
     * Limites finales de los sectores 12 a 23,
     * expresados como desplazamientos desde 0x08100000.
     */
    static const uint32_t sector_ends[12] =
    {
        0x00004000U,  /* Sector 12 */
        0x00008000U,  /* Sector 13 */
        0x0000C000U,  /* Sector 14 */
        0x00010000U,  /* Sector 15 */
        0x00020000U,  /* Sector 16 */
        0x00040000U,  /* Sector 17 */
        0x00060000U,  /* Sector 18 */
        0x00080000U,  /* Sector 19 */
        0x000A0000U,  /* Sector 20 */
        0x000C0000U,  /* Sector 21 */
        0x000E0000U,  /* Sector 22 */
        0x00100000U   /* Sector 23 */
    };

    for (uint32_t i = 0U; i < 12U; i++)
    {
        if (game_size <= sector_ends[i])
        {
            return i + 1U;
        }
    }

    return 0U;
}


static HAL_StatusTypeDef Boot_EraseGameFlashImpl(uint32_t game_size)
{
    uint32_t sectors = Boot_CalculateGameSectors(game_size);

    /* Evitar tamaños invalidos */
    if (sectors == 0U || sectors > 12U)
    {
        return HAL_ERROR;
    }

    /* Limitar el borrado a los sectores de videojuegos */
    if ((GAME_FIRST_SECTOR + sectors - 1U) > GAME_LAST_SECTOR)
    {
        return HAL_ERROR;
    }

    FLASH_EraseInitTypeDef erase = {0};
    uint32_t sector_error = 0xFFFFFFFFU;

    erase.TypeErase = FLASH_TYPEERASE_SECTORS;
    erase.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    erase.Sector = GAME_FIRST_SECTOR;
    erase.NbSectors = sectors;

    /* Desbloquear Flash */
    if (HAL_FLASH_Unlock() != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* Borrar los sectores seleccionados */
    HAL_StatusTypeDef result =
        HAL_FLASHEx_Erase(&erase, &sector_error);

    /* Bloquear Flash nuevamente */
    HAL_FLASH_Lock();

    return result;
}

static HAL_StatusTypeDef Boot_EraseGameFlash(uint32_t game_size)
{
    uint32_t start = HAL_GetTick();
    BootVisual_Update(40U,"BORRANDO FLASH");
    HAL_StatusTypeDef result = Boot_EraseGameFlashImpl(game_size);
    if (result == HAL_OK) BootVisual_Update(55U,"INSTALANDO JUEGO");
    RTC->BKP15R = HAL_GetTick() - start;
    
    return result;
}


/* Buffer compartido: el bootloader es monohilo. No se reserva en la pila. */
#define BOOT_IO_CHUNK 4096U
static uint32_t boot_io_words[BOOT_IO_CHUNK / sizeof(uint32_t)];

static HAL_StatusTypeDef Boot_WriteGameFlashImpl(
    FIL *file, uint32_t game_size)
{
    if (file == NULL || game_size < 8U || game_size > GAME_FLASH_SIZE)
        return HAL_ERROR;
    if (boot_ram_size == game_size)
    {
        if (HAL_FLASH_Unlock() != HAL_OK) return HAL_ERROR;
        HAL_StatusTypeDef status = HAL_OK;
        const volatile uint32_t *ram = (const volatile uint32_t *)BOOT_RAM_BASE;
        for (uint32_t i=0U; i<(game_size+3U)/4U; ++i)
        {
            uint32_t address=GAME_FLASH_START+4U*i;
            uint32_t word=ram[i];
            if (address>GAME_FLASH_END-4U ||
                HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,address,word)!=HAL_OK ||
                *(volatile uint32_t *)address!=word)
            { status=HAL_ERROR; break; }
            if ((i & 1023U)==1023U) BootVisual_Update(55U+40U*((i+1U)*4U)/game_size,"INSTALANDO JUEGO");
        }
        HAL_FLASH_Lock();
        boot_ram_size=0U;
        return status;
    }
    if (f_lseek(file, 0U) != FR_OK || HAL_FLASH_Unlock() != HAL_OK)
        return HAL_ERROR;

    uint32_t address = GAME_FLASH_START;
    uint32_t remaining = game_size;
    HAL_StatusTypeDef result = HAL_OK;
    uint8_t *buffer = (uint8_t *)boot_io_words;

    while (remaining > 0U)
    {
        UINT bytes_read = 0U;
        UINT to_read = remaining > BOOT_IO_CHUNK ? BOOT_IO_CHUNK : (UINT)remaining;
        if (f_read(file, buffer, to_read, &bytes_read) != FR_OK || bytes_read != to_read)
        {
            result = HAL_ERROR;
            break;
        }
        /* Completar la ultima palabra con 0xFF si no esta alineada. */
        for (UINT i = to_read; i < ((to_read + 3U) & ~3U); ++i)
            buffer[i] = 0xFFU;
        for (UINT i = 0U; i < (to_read + 3U) / 4U; ++i)
        {
            uint32_t word = boot_io_words[i];
            if (address > GAME_FLASH_END - 4U ||
                HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address, word) != HAL_OK ||
                *(volatile uint32_t *)address != word)
            {
                result = HAL_ERROR;
                break;
            }
            address += 4U;
        }
        if (result != HAL_OK)
            break;
        remaining -= to_read;
        BootVisual_Update(55U+40U*(game_size-remaining)/game_size,"INSTALANDO JUEGO");
    }
    HAL_FLASH_Lock();
    return result;
}

static HAL_StatusTypeDef Boot_WriteGameFlash(FIL *file, uint32_t game_size)
{
    uint32_t start = HAL_GetTick();
    HAL_StatusTypeDef result = Boot_WriteGameFlashImpl(file, game_size);
    if(result==HAL_OK) BootVisual_Update(95U,"VERIFICANDO FLASH");
    RTC->BKP16R = HAL_GetTick() - start;
    Boot_ProfileSD();
    return result;
}

/* CRC32 IEEE reflejado: mismo polinomio y resultado que zlib.
   Tabla de 16 entradas para procesar dos nibbles por byte. */
static const uint32_t boot_crc32_table[16] =
{
    0x00000000U, 0x1DB71064U, 0x3B6E20C8U, 0x26D930ACU,
    0x76DC4190U, 0x6B6B51F4U, 0x4DB26158U, 0x5005713CU,
    0xEDB88320U, 0xF00F9344U, 0xD6D6A3E8U, 0xCB61B38CU,
    0x9B64C2B0U, 0x86D3D2D4U, 0xA00AE278U, 0xBDBDF21CU
};

/* CRC32 IEEE: el F429 usa 0x04C11DB7 no reflejado, reset 0xFFFFFFFF.
 * RBIT de cada palabra little-endian y del resultado permite obtener zlib.
 * Los ultimos 0..3 bytes se procesan por software, sin rellenarlos. */
static uint32_t Boot_CRCBytes(uint32_t crc, const uint8_t *data, uint32_t size)
{
    for (uint32_t i = 0U; i < size; ++i)
    {
        crc = (crc >> 4U) ^ boot_crc32_table[(crc ^ data[i]) & 0x0FU];
        crc = (crc >> 4U) ^ boot_crc32_table[(crc ^ (data[i] >> 4U)) & 0x0FU];
    }
    return crc;
}
static uint8_t boot_crc_hw_checked;
static uint8_t boot_crc_hw_ok;
static void Boot_CRCBegin(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_CRCEN;
    (void)RCC->AHB1ENR;
    if (!boot_crc_hw_checked)
    {
        static const uint8_t last = '9';
        CRC->CR = CRC_CR_RESET;
        CRC->DR = __RBIT(0x34333231U);
        CRC->DR = __RBIT(0x38373635U);
        boot_crc_hw_ok = (uint8_t)(~Boot_CRCBytes(__RBIT(CRC->DR), &last, 1U) == 0xCBF43926U);
        boot_crc_hw_checked = 1U;
    }
    CRC->CR = CRC_CR_RESET;
}
static void Boot_CRCEnd(void)
{
    RCC->AHB1ENR &= ~RCC_AHB1ENR_CRCEN;
    (void)RCC->AHB1ENR;
}
static uint32_t Boot_CRCUpdate(uint32_t crc, const uint32_t *words, uint32_t size)
{
    if (!boot_crc_hw_ok)
        return Boot_CRCBytes(crc, (const uint8_t *)words, size);
    uint32_t count = size / 4U;
    for (uint32_t i = 0U; i < count; ++i)
        CRC->DR = __RBIT(words[i]);
    /* Solo el ultimo bloque puede contener bytes restantes. */
    return Boot_CRCBytes(__RBIT(CRC->DR), (const uint8_t *)(words + count), size % 4U);
}
static HAL_StatusTypeDef Boot_CalculateGameCRC32Stream(
    FIL *file, uint32_t game_size, uint32_t *crc_out)
{
    if (file == NULL || crc_out == NULL || game_size < 8U || game_size > GAME_FLASH_SIZE)
        return HAL_ERROR;
    *crc_out = 0U;
    if (f_lseek(file, 0U) != FR_OK)
        return HAL_ERROR;
    uint32_t start = HAL_GetTick();
    Boot_CRCBegin();
    uint32_t remaining = game_size;
    uint32_t crc = 0xFFFFFFFFU;
    HAL_StatusTypeDef result = HAL_OK;
    while (remaining > 0U)
    {
        UINT to_read = remaining > BOOT_IO_CHUNK ? BOOT_IO_CHUNK : (UINT)remaining;
        UINT bytes_read = 0U;
        if (f_read(file, (uint8_t *)boot_io_words, to_read, &bytes_read) != FR_OK || bytes_read != to_read)
        {
            result = HAL_ERROR;
            break;
        }
        crc = Boot_CRCUpdate(crc, boot_io_words, bytes_read);
        remaining -= bytes_read;
        BootVisual_Update(10U+30U*(game_size-remaining)/game_size,"VALIDANDO BIN");
    }
    Boot_CRCEnd();
    RTC->BKP14R = HAL_GetTick() - start;
    Boot_ProfileSD();
    if (result == HAL_OK)
        *crc_out = ~crc;
    return result;
}
/* Stage exact file once, then CRC the actual SDRAM bytes before erasing Flash.
 * If SDRAM fails, retry the unmodified V3 streaming path before any erase. */
static HAL_StatusTypeDef Boot_CalculateGameCRC32(FIL *file, uint32_t game_size,
                                                uint32_t *crc_out, uint32_t expected)
{
    if (!file || !crc_out || game_size < 8U || game_size > GAME_FLASH_SIZE) return HAL_ERROR;
    uint32_t start=HAL_GetTick();
    boot_ram_size=0U; *crc_out=0U;
    if (boot_ram_ready && f_lseek(file,0U)==FR_OK)
    {
        uint32_t offset=0U;
        volatile uint32_t *ram=(volatile uint32_t *)BOOT_RAM_BASE;
        while (offset<game_size)
        {
            UINT count=game_size-offset>BOOT_IO_CHUNK?BOOT_IO_CHUNK:game_size-offset;
            UINT got=0U;
            if (f_read(file,(uint8_t *)boot_io_words,count,&got)!=FR_OK || got!=count) break;
            for (UINT i=count;i<((count+3U)&~3U);++i) ((uint8_t *)boot_io_words)[i]=0xFFU;
            for (UINT i=0U;i<(count+3U)/4U;++i) ram[offset/4U+i]=boot_io_words[i];
            offset+=count;
            BootVisual_Update(10U+30U*offset/game_size,"LEYENDO DATOS");
        }
        if (offset==game_size)
        {
            __DSB(); Boot_CRCBegin();
            uint32_t crc=~Boot_CRCUpdate(0xFFFFFFFFU,(const uint32_t *)BOOT_RAM_BASE,game_size);
            Boot_CRCEnd();
            if (crc==expected)
            {
                *crc_out=crc; boot_ram_size=game_size; boot_profile_flags|=BOOT_RAM_USED;
                RTC->BKP14R=HAL_GetTick()-start; Boot_ProfileSD(); return HAL_OK;
            }
        }
    }
    boot_profile_flags|=BOOT_RAM_FALLBACK;
    /* Reset FatFs file error? FatFs lseek cannot clear persistent error. Caller
       will reject the file safely if an actual SD I/O error remains. */
    HAL_StatusTypeDef result=Boot_CalculateGameCRC32Stream(file,game_size,crc_out);
    RTC->BKP14R=HAL_GetTick()-start; Boot_ProfileSD(); return result;
}
static uint32_t Boot_CalculateFlashCRC32(uint32_t size)
{
    uint32_t start = HAL_GetTick();
    Boot_CRCBegin();
    uint32_t crc = ~Boot_CRCUpdate(0xFFFFFFFFU, (const uint32_t *)GAME_FLASH_START, size);
    Boot_CRCEnd();
    if (boot_flash_crc_calls++ == 0U)
        RTC->BKP12R = HAL_GetTick() - start;
    else
        RTC->BKP17R = HAL_GetTick() - start;
    return crc;
}

static uint32_t Boot_InstallCyberVirus(void)
{
    FIL file;
    uint32_t crc = 0U;

    /* 1. Abrir el videojuego */
    if (f_open(&file, GAME_CYBER_VIRUS_FILE, FA_READ) != FR_OK)
    {
        return 1U;
    }

    uint32_t size = (uint32_t)f_size(&file);

    /* 2. Verificar tamaño y sectores */
    if (size != GAME01_EXPECTED_SIZE ||
        Boot_CalculateGameSectors(size) != 12U)
    {
        f_close(&file);
        return 2U;
    }

    /* Unica validacion completa de Cyber Virus antes de borrar Flash. */
    HAL_StatusTypeDef crc_result = Boot_CalculateGameCRC32(&file, size, &crc, GAME01_EXPECTED_CRC32);
    RTC->BKP5R = crc;
    RTC->BKP6R = (crc_result != HAL_OK) ? 3U :
                 ((crc == GAME01_EXPECTED_CRC32) ? 5U : 4U);
    if (crc_result != HAL_OK || crc != GAME01_EXPECTED_CRC32)
    {
        f_close(&file);
        return 3U;
    }
    RTC->BKP7R = 1U; /* Autorizacion real tras comprobar CRC. */

    /* La comprobacion inicial en main ya descarto el arranque rapido. */

/* 4. Borrar exclusivamente los sectores del juego */
    if (Boot_EraseGameFlash(size) != HAL_OK)
    {
        f_close(&file);
        return 4U;
    }

    /* 5. Copiar el videojuego desde la microSD */
    if (Boot_WriteGameFlash(&file, size) != HAL_OK)
    {
        f_close(&file);
        return 5U;
    }

    f_close(&file);

    /* 6. Verificar el contenido instalado */
    if (Boot_CalculateFlashCRC32(size) != GAME01_EXPECTED_CRC32)
    {
        return 6U;
    }

    /* Instalacion completada y verificada */
    return 7U;
}

static uint32_t Boot_InstallBeatRush(void)
{
    FIL file;
    uint32_t crc = 0U;

    /* 1. Abrir el videojuego */
    if (f_open(&file, GAME_BEAT_RUSH_FILE, FA_READ) != FR_OK)
    {
        return 1U;
    }

    uint32_t size = (uint32_t)f_size(&file);

    /* 2. Verificar tamaño y sectores */
    if (size != GAME02_EXPECTED_SIZE ||
        Boot_CalculateGameSectors(size) != 9U)
    {
        f_close(&file);
        return 2U;
    }

    /* 3. Verificar CRC antes de borrar */
    if (Boot_CalculateGameCRC32(&file, size, &crc, GAME02_EXPECTED_CRC32) != HAL_OK ||
        crc != GAME02_EXPECTED_CRC32)
    {
        f_close(&file);
        return 3U;
    }

    /* La comprobacion inicial en main ya descarto el arranque rapido. */

/* 4. Borrar exclusivamente los sectores del juego */
    if (Boot_EraseGameFlash(size) != HAL_OK)
    {
        f_close(&file);
        return 4U;
    }

    /* 5. Copiar videojuego desde microSD */
    if (Boot_WriteGameFlash(&file, size) != HAL_OK)
    {
        f_close(&file);
        return 5U;
    }

    f_close(&file);

    /* 6. Verificar el contenido instalado */
    if (Boot_CalculateFlashCRC32(size) != GAME02_EXPECTED_CRC32)
    {
        return 6U;
    }

    /* Instalacion completada y verificada */
    return 7U;
}

static uint32_t Boot_InstallBitByBit(void)
{
    FIL file;
    uint32_t crc = 0U;

    /* 1. Abrir el videojuego */
    if (f_open(&file, GAME03_FILE, FA_READ) != FR_OK)
    {
        return 1U;
    }

    uint32_t size = (uint32_t)f_size(&file);

    /* 2. Verificar tamaño y sectores */
    if (size != GAME03_EXPECTED_SIZE ||
        Boot_CalculateGameSectors(size) != GAME03_EXPECTED_SECTORS)
    {
        f_close(&file);
        return 2U;
    }

    /* 3. Verificar CRC antes de borrar */
    if (Boot_CalculateGameCRC32(&file, size, &crc, GAME03_EXPECTED_CRC32) != HAL_OK ||
        crc != GAME03_EXPECTED_CRC32)
    {
        f_close(&file);
        return 3U;
    }

    /* La comprobacion inicial en main ya descarto el arranque rapido. */

/* 4. Borrar exclusivamente los sectores del juego */
    if (Boot_EraseGameFlash(size) != HAL_OK)
    {
        f_close(&file);
        return 4U;
    }

    /* 5. Copiar videojuego desde microSD */
    if (Boot_WriteGameFlash(&file, size) != HAL_OK)
    {
        f_close(&file);
        return 5U;
    }

    f_close(&file);

    /* 6. Verificar el contenido instalado */
    if (Boot_CalculateFlashCRC32(size) != GAME03_EXPECTED_CRC32)
    {
        return 6U;
    }

    /* Instalacion completada y verificada */
    return 7U;
}

static uint32_t Boot_InstallJumpExe(void)
{
    FIL file;
    uint32_t crc = 0U;

    /* 1. Abrir el videojuego */
    if (f_open(&file, GAME04_FILE, FA_READ) != FR_OK)
    {
        return 1U;
    }

    uint32_t size = (uint32_t)f_size(&file);

    /* 2. Verificar tamaño y sectores */
    if (size != GAME04_EXPECTED_SIZE ||
        Boot_CalculateGameSectors(size) != GAME04_EXPECTED_SECTORS)
    {
        f_close(&file);
        return 2U;
    }

    /* 3. Verificar CRC antes de borrar */
    if (Boot_CalculateGameCRC32(&file, size, &crc, GAME04_EXPECTED_CRC32) != HAL_OK ||
        crc != GAME04_EXPECTED_CRC32)
    {
        f_close(&file);
        return 3U;
    }

    /* La comprobacion inicial en main ya descarto el arranque rapido. */

/* 4. Borrar exclusivamente los sectores del juego */
    if (Boot_EraseGameFlash(size) != HAL_OK)
    {
        f_close(&file);
        return 4U;
    }

    /* 5. Copiar videojuego desde microSD */
    if (Boot_WriteGameFlash(&file, size) != HAL_OK)
    {
        f_close(&file);
        return 5U;
    }

    f_close(&file);

    /* 6. Verificar el contenido instalado */
    if (Boot_CalculateFlashCRC32(size) != GAME04_EXPECTED_CRC32)
    {
        return 6U;
    }

    /* Instalacion completada y verificada */
    return 7U;
}

static uint32_t Boot_InstallPopProtocol(void)
{
    FIL file;
    uint32_t crc = 0U;

    /* 1. Abrir el videojuego */
    if (f_open(&file, GAME05_FILE, FA_READ) != FR_OK)
    {
        return 1U;
    }

    uint32_t size = (uint32_t)f_size(&file);

    /* 2. Verificar tamaño y sectores */
    if (size != GAME05_EXPECTED_SIZE ||
        Boot_CalculateGameSectors(size) != GAME05_EXPECTED_SECTORS)
    {
        f_close(&file);
        return 2U;
    }

    /* 3. Verificar CRC antes de borrar */
    if (Boot_CalculateGameCRC32(&file, size, &crc, GAME05_EXPECTED_CRC32) != HAL_OK ||
        crc != GAME05_EXPECTED_CRC32)
    {
        f_close(&file);
        return 3U;
    }

    /* La comprobacion inicial en main ya descarto el arranque rapido. */

/* 4. Borrar exclusivamente los sectores del juego */
    if (Boot_EraseGameFlash(size) != HAL_OK)
    {
        f_close(&file);
        return 4U;
    }

    /* 5. Copiar videojuego desde microSD */
    if (Boot_WriteGameFlash(&file, size) != HAL_OK)
    {
        f_close(&file);
        return 5U;
    }

    f_close(&file);

    /* 6. Verificar el contenido instalado */
    if (Boot_CalculateFlashCRC32(size) != GAME05_EXPECTED_CRC32)
    {
        return 6U;
    }

    /* Instalacion completada y verificada */
    return 7U;
}

static uint32_t Boot_InstallTicDogCat(void)
{
    FIL file;
    uint32_t crc = 0U;

    /* 1. Abrir el videojuego */
    if (f_open(&file, GAME06_FILE, FA_READ) != FR_OK)
    {
        return 1U;
    }

    uint32_t size = (uint32_t)f_size(&file);

    /* 2. Verificar tamaño y sectores */
    if (size != GAME06_EXPECTED_SIZE ||
        Boot_CalculateGameSectors(size) != GAME06_EXPECTED_SECTORS)
    {
        f_close(&file);
        return 2U;
    }

    /* 3. Verificar CRC antes de borrar */
    if (Boot_CalculateGameCRC32(&file, size, &crc, GAME06_EXPECTED_CRC32) != HAL_OK ||
        crc != GAME06_EXPECTED_CRC32)
    {
        f_close(&file);
        return 3U;
    }

    /* La comprobacion inicial en main ya descarto el arranque rapido. */

/* 4. Borrar exclusivamente los sectores del juego */
    if (Boot_EraseGameFlash(size) != HAL_OK)
    {
        f_close(&file);
        return 4U;
    }

    /* 5. Copiar videojuego desde microSD */
    if (Boot_WriteGameFlash(&file, size) != HAL_OK)
    {
        f_close(&file);
        return 5U;
    }

    f_close(&file);

    /* 6. Verificar el contenido instalado */
    if (Boot_CalculateFlashCRC32(size) != GAME06_EXPECTED_CRC32)
    {
        return 6U;
    }

    /* Instalacion completada y verificada */
    return 7U;
}

static uint32_t Boot_InstallRun404(void)
{
    FIL file;
    uint32_t crc = 0U;

    /* 1. Abrir el videojuego */
    if (f_open(&file, GAME07_FILE, FA_READ) != FR_OK)
    {
        return 1U;
    }

    uint32_t size = (uint32_t)f_size(&file);

    /* 2. Verificar tamaño y sectores */
    if (size != GAME07_EXPECTED_SIZE ||
        Boot_CalculateGameSectors(size) != GAME07_EXPECTED_SECTORS)
    {
        f_close(&file);
        return 2U;
    }

    /* 3. Verificar CRC antes de borrar */
    if (Boot_CalculateGameCRC32(&file, size, &crc, GAME07_EXPECTED_CRC32) != HAL_OK ||
        crc != GAME07_EXPECTED_CRC32)
    {
        f_close(&file);
        return 3U;
    }

    /* La comprobacion inicial en main ya descarto el arranque rapido. */

/* 4. Borrar exclusivamente los sectores del juego */
    if (Boot_EraseGameFlash(size) != HAL_OK)
    {
        f_close(&file);
        return 4U;
    }

    /* 5. Copiar videojuego desde microSD */
    if (Boot_WriteGameFlash(&file, size) != HAL_OK)
    {
        f_close(&file);
        return 5U;
    }

    f_close(&file);

    /* 6. Verificar el contenido instalado */
    if (Boot_CalculateFlashCRC32(size) != GAME07_EXPECTED_CRC32)
    {
        return 6U;
    }

    /* Instalacion completada y verificada */
    return 7U;
}

static uint32_t Boot_InstallDataWorm(void)
{
    FIL file;
    uint32_t crc = 0U;

    /* 1. Abrir el videojuego */
    if (f_open(&file, GAME08_FILE, FA_READ) != FR_OK)
    {
        return 1U;
    }

    uint32_t size = (uint32_t)f_size(&file);

    /* 2. Verificar tamaño y sectores */
    if (size != GAME08_EXPECTED_SIZE ||
        Boot_CalculateGameSectors(size) != GAME08_EXPECTED_SECTORS)
    {
        f_close(&file);
        return 2U;
    }

    /* 3. Verificar CRC antes de borrar */
    if (Boot_CalculateGameCRC32(&file, size, &crc, GAME08_EXPECTED_CRC32) != HAL_OK ||
        crc != GAME08_EXPECTED_CRC32)
    {
        f_close(&file);
        return 3U;
    }

    /* La comprobacion inicial en main ya descarto el arranque rapido. */

/* 4. Borrar exclusivamente los sectores del juego */
    if (Boot_EraseGameFlash(size) != HAL_OK)
    {
        f_close(&file);
        return 4U;
    }

    /* 5. Copiar videojuego desde microSD */
    if (Boot_WriteGameFlash(&file, size) != HAL_OK)
    {
        f_close(&file);
        return 5U;
    }

    f_close(&file);

    /* 6. Verificar el contenido instalado */
    if (Boot_CalculateFlashCRC32(size) != GAME08_EXPECTED_CRC32)
    {
        return 6U;
    }

    /* Instalacion completada y verificada */
    return 7U;
}

static uint32_t Boot_InstallPixelRally(void)
{
    FIL file;
    uint32_t crc = 0U;

    /* 1. Abrir el videojuego */
    if (f_open(&file, GAME09_FILE, FA_READ) != FR_OK)
    {
        return 1U;
    }

    uint32_t size = (uint32_t)f_size(&file);

    /* 2. Verificar tamaño y sectores */
    if (size != GAME09_EXPECTED_SIZE ||
        Boot_CalculateGameSectors(size) != GAME09_EXPECTED_SECTORS)
    {
        f_close(&file);
        return 2U;
    }

    /* 3. Verificar CRC antes de borrar */
    if (Boot_CalculateGameCRC32(&file, size, &crc, GAME09_EXPECTED_CRC32) != HAL_OK ||
        crc != GAME09_EXPECTED_CRC32)
    {
        f_close(&file);
        return 3U;
    }

    /* La comprobacion inicial en main ya descarto el arranque rapido. */

/* 4. Borrar exclusivamente los sectores del juego */
    if (Boot_EraseGameFlash(size) != HAL_OK)
    {
        f_close(&file);
        return 4U;
    }

    /* 5. Copiar videojuego desde microSD */
    if (Boot_WriteGameFlash(&file, size) != HAL_OK)
    {
        f_close(&file);
        return 5U;
    }

    f_close(&file);

    /* 6. Verificar el contenido instalado */
    if (Boot_CalculateFlashCRC32(size) != GAME09_EXPECTED_CRC32)
    {
        return 6U;
    }

    /* Instalacion completada y verificada */
    return 7U;
}

static uint32_t Boot_InstallGlitchGalaxy(void)
{
    FIL file;
    uint32_t crc = 0U;

    /* 1. Abrir el videojuego */
    if (f_open(&file, GAME10_FILE, FA_READ) != FR_OK)
    {
        return 1U;
    }

    uint32_t size = (uint32_t)f_size(&file);

    /* 2. Verificar tamaño y sectores */
    if (size != GAME10_EXPECTED_SIZE ||
        Boot_CalculateGameSectors(size) != GAME10_EXPECTED_SECTORS)
    {
        f_close(&file);
        return 2U;
    }

    /* 3. Verificar CRC antes de borrar */
    if (Boot_CalculateGameCRC32(&file, size, &crc, GAME10_EXPECTED_CRC32) != HAL_OK ||
        crc != GAME10_EXPECTED_CRC32)
    {
        f_close(&file);
        return 3U;
    }

    /* La comprobacion inicial en main ya descarto el arranque rapido. */

/* 4. Borrar exclusivamente los sectores del juego */
    if (Boot_EraseGameFlash(size) != HAL_OK)
    {
        f_close(&file);
        return 4U;
    }

    /* 5. Copiar videojuego desde microSD */
    if (Boot_WriteGameFlash(&file, size) != HAL_OK)
    {
        f_close(&file);
        return 5U;
    }

    f_close(&file);

    /* 6. Verificar el contenido instalado */
    if (Boot_CalculateFlashCRC32(size) != GAME10_EXPECTED_CRC32)
    {
        return 6U;
    }

    /* Instalacion completada y verificada */
    return 7U;
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
  /* Habilitar interrupciones al iniciar el menu */
  __enable_irq();
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI4_Init();
  MX_FATFS_Init();

  /* USER CODE BEGIN 2 */

  boot_requested_game = Boot_ReadGameRequest();

  /* ===== ARRANQUE RAPIDO DEL MENU ===== */

  if (boot_requested_game == GAME_NONE)
  {
      Boot_JumpToMenu();
  }

  Boot_ProfileStart(boot_requested_game);

  /* ===== ARRANQUE DE BEAT RUSH ===== */

  if (boot_requested_game == GAME_02)
  {
      RTC->BKP8R = 0U;
      RTC->BKP9R = 0U;

  #if GAME_INSTALL_ENABLED == 1U

      /* Comprobar si Beat Rush ya esta instalado */
      if (Boot_CalculateFlashCRC32(GAME02_EXPECTED_SIZE)
          == GAME02_EXPECTED_CRC32)
      {
          RTC->BKP8R = 7U;
      }
      else
      {
          /* Montar la microSD */
          if (Boot_Mount() == FR_OK)
          {
              boot_sd_status = 5U;

              /* Iniciar instalacion de Beat Rush */
              RTC->BKP8R = 9U;

              RTC->BKP8R = Boot_InstallBeatRush();
          }
          else
          {
              /* Error al montar microSD */
              boot_sd_status = 1U;
              RTC->BKP8R = 11U;
          }
      }

      /* Ejecutar Beat Rush si la instalacion fue exitosa */
      if (RTC->BKP8R == 7U)
      {
          RTC->BKP9R = 0x4A554D50U; // JUMP

          __DSB();

          BootVisual_Update(100U,"LISTO");
          Boot_JumpToGame();

          RTC->BKP9R = 0x5245544EU; // RETN
      }

  #else

      RTC->BKP8R = 8U;

  #endif

      /* Regresar al menu si ocurre un error */
      BootVisual_Fail(RTC->BKP8R);
      Boot_JumpToMenu();

      /* Evitar continuar si el menu no es valido */
      Error_Handler();
  }


  /* ===== ARRANQUE DE BITBYBIT ===== */

  if (boot_requested_game == GAME_03)
  {
      RTC->BKP8R = 0U;
      RTC->BKP9R = 0U;

  #if GAME_INSTALL_ENABLED == 1U

      /* Comprobar si BitByBit ya esta instalado */
      if (Boot_CalculateFlashCRC32(GAME03_EXPECTED_SIZE)
          == GAME03_EXPECTED_CRC32)
      {
          RTC->BKP8R = 7U;
      }
      else
      {
          /* Montar la microSD */
          if (Boot_Mount() == FR_OK)
          {
              boot_sd_status = 5U;

              /* Iniciar instalacion de BitByBit */
              RTC->BKP8R = 9U;

              RTC->BKP8R = Boot_InstallBitByBit();
          }
          else
          {
              /* Error al montar microSD */
              boot_sd_status = 1U;
              RTC->BKP8R = 11U;
          }
      }

      /* Ejecutar BitByBit si la instalacion fue exitosa */
      if (RTC->BKP8R == 7U)
      {
          RTC->BKP9R = 0x4A554D50U; // JUMP

          __DSB();

          BootVisual_Update(100U,"LISTO");
          Boot_JumpToGame();

          RTC->BKP9R = 0x5245544EU; // RETN
      }

  #else

      RTC->BKP8R = 8U;

  #endif

      /* Regresar al menu si ocurre un error */
      BootVisual_Fail(RTC->BKP8R);
      Boot_JumpToMenu();

      /* Evitar continuar si el menu no es valido */
      Error_Handler();
  }


  /* ===== ARRANQUE DE JUMP.EXE ===== */

  if (boot_requested_game == GAME_04)
  {
      RTC->BKP8R = 0U;
      RTC->BKP9R = 0U;

  #if GAME_INSTALL_ENABLED == 1U

      /* Comprobar si JumpExe ya esta instalado */
      if (Boot_CalculateFlashCRC32(GAME04_EXPECTED_SIZE)
          == GAME04_EXPECTED_CRC32)
      {
          RTC->BKP8R = 7U;
      }
      else
      {
          /* Montar la microSD */
          if (Boot_Mount() == FR_OK)
          {
              boot_sd_status = 5U;

              /* Iniciar instalacion de JumpExe */
              RTC->BKP8R = 9U;

              RTC->BKP8R = Boot_InstallJumpExe();
          }
          else
          {
              /* Error al montar microSD */
              boot_sd_status = 1U;
              RTC->BKP8R = 11U;
          }
      }

      /* Ejecutar JumpExe si la instalacion fue exitosa */
      if (RTC->BKP8R == 7U)
      {
          RTC->BKP9R = 0x4A554D50U; // JUMP

          __DSB();

          BootVisual_Update(100U,"LISTO");
          Boot_JumpToGame();

          RTC->BKP9R = 0x5245544EU; // RETN
      }

  #else

      RTC->BKP8R = 8U;

  #endif

      /* Regresar al menu si ocurre un error */
      BootVisual_Fail(RTC->BKP8R);
      Boot_JumpToMenu();

      /* Evitar continuar si el menu no es valido */
      Error_Handler();
  }


  /* ===== ARRANQUE DE POP PROTOCOL ===== */

  if (boot_requested_game == GAME_05)
  {
      RTC->BKP8R = 0U;
      RTC->BKP9R = 0U;

  #if GAME_INSTALL_ENABLED == 1U

      /* Comprobar si PopProtocol ya esta instalado */
      if (Boot_CalculateFlashCRC32(GAME05_EXPECTED_SIZE)
          == GAME05_EXPECTED_CRC32)
      {
          RTC->BKP8R = 7U;
      }
      else
      {
          /* Montar la microSD */
          if (Boot_Mount() == FR_OK)
          {
              boot_sd_status = 5U;

              /* Iniciar instalacion de PopProtocol */
              RTC->BKP8R = 9U;

              RTC->BKP8R = Boot_InstallPopProtocol();
          }
          else
          {
              /* Error al montar microSD */
              boot_sd_status = 1U;
              RTC->BKP8R = 11U;
          }
      }

      /* Ejecutar PopProtocol si la instalacion fue exitosa */
      if (RTC->BKP8R == 7U)
      {
          RTC->BKP9R = 0x4A554D50U; // JUMP

          __DSB();

          BootVisual_Update(100U,"LISTO");
          Boot_JumpToGame();

          RTC->BKP9R = 0x5245544EU; // RETN
      }

  #else

      RTC->BKP8R = 8U;

  #endif

      /* Regresar al menu si ocurre un error */
      BootVisual_Fail(RTC->BKP8R);
      Boot_JumpToMenu();

      /* Evitar continuar si el menu no es valido */
      Error_Handler();
  }


  /* ===== ARRANQUE DE TICDOGCAT ===== */

  if (boot_requested_game == GAME_06)
  {
      RTC->BKP8R = 0U;
      RTC->BKP9R = 0U;

  #if GAME_INSTALL_ENABLED == 1U

      /* Comprobar si TicDogCat ya esta instalado */
      if (Boot_CalculateFlashCRC32(GAME06_EXPECTED_SIZE)
          == GAME06_EXPECTED_CRC32)
      {
          RTC->BKP8R = 7U;
      }
      else
      {
          /* Montar la microSD */
          if (Boot_Mount() == FR_OK)
          {
              boot_sd_status = 5U;

              /* Iniciar instalacion de TicDogCat */
              RTC->BKP8R = 9U;

              RTC->BKP8R = Boot_InstallTicDogCat();
          }
          else
          {
              /* Error al montar microSD */
              boot_sd_status = 1U;
              RTC->BKP8R = 11U;
          }
      }

      /* Ejecutar TicDogCat si la instalacion fue exitosa */
      if (RTC->BKP8R == 7U)
      {
          RTC->BKP9R = 0x4A554D50U; // JUMP

          __DSB();

          BootVisual_Update(100U,"LISTO");
          Boot_JumpToGame();

          RTC->BKP9R = 0x5245544EU; // RETN
      }

  #else

      RTC->BKP8R = 8U;

  #endif

      /* Regresar al menu si ocurre un error */
      BootVisual_Fail(RTC->BKP8R);
      Boot_JumpToMenu();

      /* Evitar continuar si el menu no es valido */
      Error_Handler();
  }


  /* ===== ARRANQUE DE RUN404 ===== */

  if (boot_requested_game == GAME_07)
  {
      RTC->BKP8R = 0U;
      RTC->BKP9R = 0U;

  #if GAME_INSTALL_ENABLED == 1U

      /* Comprobar si Run404 ya esta instalado */
      if (Boot_CalculateFlashCRC32(GAME07_EXPECTED_SIZE)
          == GAME07_EXPECTED_CRC32)
      {
          RTC->BKP8R = 7U;
      }
      else
      {
          /* Montar la microSD */
          if (Boot_Mount() == FR_OK)
          {
              boot_sd_status = 5U;

              /* Iniciar instalacion de Run404 */
              RTC->BKP8R = 9U;

              RTC->BKP8R = Boot_InstallRun404();
          }
          else
          {
              /* Error al montar microSD */
              boot_sd_status = 1U;
              RTC->BKP8R = 11U;
          }
      }

      /* Ejecutar Run404 si la instalacion fue exitosa */
      if (RTC->BKP8R == 7U)
      {
          RTC->BKP9R = 0x4A554D50U; // JUMP

          __DSB();

          BootVisual_Update(100U,"LISTO");
          Boot_JumpToGame();

          RTC->BKP9R = 0x5245544EU; // RETN
      }

  #else

      RTC->BKP8R = 8U;

  #endif

      /* Regresar al menu si ocurre un error */
      BootVisual_Fail(RTC->BKP8R);
      Boot_JumpToMenu();

      /* Evitar continuar si el menu no es valido */
      Error_Handler();
  }


  /* ===== ARRANQUE DE DATAWORM ===== */

  if (boot_requested_game == GAME_08)
  {
      RTC->BKP8R = 0U;
      RTC->BKP9R = 0U;

  #if GAME_INSTALL_ENABLED == 1U

      /* Comprobar si DataWorm ya esta instalado */
      if (Boot_CalculateFlashCRC32(GAME08_EXPECTED_SIZE)
          == GAME08_EXPECTED_CRC32)
      {
          RTC->BKP8R = 7U;
      }
      else
      {
          /* Montar la microSD */
          if (Boot_Mount() == FR_OK)
          {
              boot_sd_status = 5U;

              /* Iniciar instalacion de DataWorm */
              RTC->BKP8R = 9U;

              RTC->BKP8R = Boot_InstallDataWorm();
          }
          else
          {
              /* Error al montar microSD */
              boot_sd_status = 1U;
              RTC->BKP8R = 11U;
          }
      }

      /* Ejecutar DataWorm si la instalacion fue exitosa */
      if (RTC->BKP8R == 7U)
      {
          RTC->BKP9R = 0x4A554D50U; // JUMP

          __DSB();

          BootVisual_Update(100U,"LISTO");
          Boot_JumpToGame();

          RTC->BKP9R = 0x5245544EU; // RETN
      }

  #else

      RTC->BKP8R = 8U;

  #endif

      /* Regresar al menu si ocurre un error */
      BootVisual_Fail(RTC->BKP8R);
      Boot_JumpToMenu();

      /* Evitar continuar si el menu no es valido */
      Error_Handler();
  }


  /* ===== ARRANQUE DE PIXELRALLY ===== */

  if (boot_requested_game == GAME_09)
  {
      RTC->BKP8R = 0U;
      RTC->BKP9R = 0U;

  #if GAME_INSTALL_ENABLED == 1U

      /* Comprobar si PixelRally ya esta instalado */
      if (Boot_CalculateFlashCRC32(GAME09_EXPECTED_SIZE)
          == GAME09_EXPECTED_CRC32)
      {
          RTC->BKP8R = 7U;
      }
      else
      {
          /* Montar la microSD */
          if (Boot_Mount() == FR_OK)
          {
              boot_sd_status = 5U;

              /* Iniciar instalacion de PixelRally */
              RTC->BKP8R = 9U;

              RTC->BKP8R = Boot_InstallPixelRally();
          }
          else
          {
              /* Error al montar microSD */
              boot_sd_status = 1U;
              RTC->BKP8R = 11U;
          }
      }

      /* Ejecutar PixelRally si la instalacion fue exitosa */
      if (RTC->BKP8R == 7U)
      {
          RTC->BKP9R = 0x4A554D50U; // JUMP

          __DSB();

          BootVisual_Update(100U,"LISTO");
          Boot_JumpToGame();

          RTC->BKP9R = 0x5245544EU; // RETN
      }

  #else

      RTC->BKP8R = 8U;

  #endif

      /* Regresar al menu si ocurre un error */
      BootVisual_Fail(RTC->BKP8R);
      Boot_JumpToMenu();

      /* Evitar continuar si el menu no es valido */
      Error_Handler();
  }


  /* ===== ARRANQUE DE GLITCHGALAXY ===== */

  if (boot_requested_game == GAME_10)
  {
      RTC->BKP8R = 0U;
      RTC->BKP9R = 0U;

  #if GAME_INSTALL_ENABLED == 1U

      /* Comprobar si GlitchGalaxy ya esta instalado */
      if (Boot_CalculateFlashCRC32(GAME10_EXPECTED_SIZE)
          == GAME10_EXPECTED_CRC32)
      {
          RTC->BKP8R = 7U;
      }
      else
      {
          /* Montar la microSD */
          if (Boot_Mount() == FR_OK)
          {
              boot_sd_status = 5U;

              /* Iniciar instalacion de GlitchGalaxy */
              RTC->BKP8R = 9U;

              RTC->BKP8R = Boot_InstallGlitchGalaxy();
          }
          else
          {
              /* Error al montar microSD */
              boot_sd_status = 1U;
              RTC->BKP8R = 11U;
          }
      }

      /* Ejecutar GlitchGalaxy si la instalacion fue exitosa */
      if (RTC->BKP8R == 7U)
      {
          RTC->BKP9R = 0x4A554D50U; // JUMP

          __DSB();

          BootVisual_Update(100U,"LISTO");
          Boot_JumpToGame();

          RTC->BKP9R = 0x5245544EU; // RETN
      }

  #else

      RTC->BKP8R = 8U;

  #endif

      /* Regresar al menu si ocurre un error */
      BootVisual_Fail(RTC->BKP8R);
      Boot_JumpToMenu();

      /* Evitar continuar si el menu no es valido */
      Error_Handler();
  }


  /* ===== ARRANQUE RAPIDO DE CYBER VIRUS ===== */

  if (boot_requested_game == GAME_CYBER_VIRUS)
  {
      /* Comprobar si el juego ya esta instalado en Flash */
      if (Boot_CalculateFlashCRC32(GAME01_EXPECTED_SIZE)
          == GAME01_EXPECTED_CRC32)
      {
          /* Juego instalado y verificado */
          RTC->BKP8R = 7U;

          /* Registrar intento de salto */
          RTC->BKP9R = 0x4A554D50U; // JUMP
          __DSB();

          /* Ejecutar directamente sin leer la microSD */
          BootVisual_Update(100U,"LISTO");
          Boot_JumpToGame();
      }
  }


  /* ===== PRUEBA DE LECTURA DESDE MICROSD ===== */

  boot_sd_status = 0;

  /* Montar el sistema de archivos */

  if (Boot_Mount() == FR_OK)
  {

      FIL archivo;

      /* Abrir la imagen del primer menu */
      if (f_open(&archivo, "0:/MENU1.RAW", FA_READ) == FR_OK)
      {
          /* Verificar los 153600 bytes esperados */
          if (f_size(&archivo) == 153600U)
          {
              uint8_t buffer[16];
              UINT bytes_leidos = 0;

              /* Leer los primeros 16 bytes */
              if (f_read(&archivo, buffer,
                         sizeof(buffer),
                         &bytes_leidos) == FR_OK &&
                  bytes_leidos == sizeof(buffer))
              {
                  boot_sd_status = 5; // Lectura correcta
              }
              else
              {
                  boot_sd_status = 4; // Error de lectura
              }
          }
          else
          {
              boot_sd_status = 3; // Tamano inesperado
          }

          f_close(&archivo);
      }
      else
      {
          boot_sd_status = 2; // No se pudo abrir
      }
  }
  else
  {
      boot_sd_status = 1; // Error al montar
  }


  /* ===== PRUEBA DE LECTURA DE CYBER VIRUS ===== */

  uint32_t game_status = 0U;
  uint32_t game_size = 0U;

  FIL game_file;

  if (f_open(&game_file, GAME_CYBER_VIRUS_FILE, FA_READ) == FR_OK)
  {
      game_size = (uint32_t)f_size(&game_file);

      if (game_size >= 8U && game_size <= 1024U * 1024U)
      {
          uint32_t vectors[2] = {0U, 0U};
          UINT bytes_read = 0U;

          if (f_read(&game_file, vectors, sizeof(vectors),
                     &bytes_read) == FR_OK &&
              bytes_read == sizeof(vectors))
          {
              uint32_t stack = vectors[0];
              uint32_t reset = vectors[1];

              if (stack >= 0x20000000U &&
                  stack <= 0x20030000U &&
                  (stack & 7U) == 0U &&
                  (reset & 1U) != 0U &&
                  (reset & ~1U) >= 0x08100000U &&
                  (reset & ~1U) < 0x08200000U)
              {
                  game_status = 5U; // Archivo valido
              }
              else
              {
                  game_status = 4U; // Vectores invalidos
              }
          }
          else
          {
              game_status = 3U; // Error de lectura
          }
      }
      else
      {
          game_status = 2U; // Tamano invalido
      }


      /* El CRC completo se comprueba una sola vez en Boot_InstallCyberVirus,
         antes de borrar Flash. Aqui solo se comprueban tamano y vectores. */

      f_close(&game_file);
  }
  else
  {
      game_status = 1U; // No se encontro el archivo
  }

  /* Guardar resultados para consultarlos con STM32CubeProgrammer */
  __HAL_RCC_PWR_CLK_ENABLE();
  PWR->CR |= PWR_CR_DBP;
  (void)PWR->CR;


  RTC->BKP2R = game_status;
  RTC->BKP3R = game_size;

  /* Calcular los sectores necesarios para Cyber Virus */
  if (game_status == 5U)
  {
      RTC->BKP4R = Boot_CalculateGameSectors(game_size);
  }
  else
  {
      RTC->BKP4R = 0U;
  }

  /* Resultados de la comprobacion CRC32 */
  RTC->BKP5R = 0U;
  RTC->BKP6R = 0U;


  /* Autorizar la comprobacion previa: el instalador valida CRC antes de borrar. */
  uint32_t game_install_ready = 0U;

  if (boot_requested_game == GAME_CYBER_VIRUS &&
      game_status == 5U &&
      game_size == GAME01_EXPECTED_SIZE &&
      Boot_CalculateGameSectors(game_size) == 12U)
  {
      game_install_ready = 1U;
  }

  /* Solo el instalador puede autorizar el borrado tras validar CRC. */
  RTC->BKP7R = 0U;


  /* ===== CONTROL DE INSTALACION ===== */

  /* 0 = No solicitada */
  RTC->BKP8R = 0U;

  if (game_install_ready == 1U)
  {
#if GAME_INSTALL_ENABLED == 1U

    /* Registrar que la instalacion ha comenzado */
    RTC->BKP8R = 9U;

    /* Borrar, escribir y verificar Cyber Virus */
    RTC->BKP8R = Boot_InstallCyberVirus();

  #else

      /* Modo de prueba: no borrar ni escribir Flash */
      RTC->BKP8R = 8U;

  #endif
  }


  /* ===== EJECUTAR CYBER VIRUS ===== */

  #if GAME_INSTALL_ENABLED == 1U


  if (boot_requested_game == GAME_CYBER_VIRUS &&
      game_install_ready == 1U &&
      RTC->BKP8R == 7U)
  {
      /* Registrar que intentamos ejecutar el juego */
      RTC->BKP9R = 0x4A554D50U; // "JUMP"
      __DSB();

      BootVisual_Update(100U,"LISTO");
      Boot_JumpToGame();

      /* Solo se ejecuta si la funcion regresa */
      RTC->BKP9R = 0x5245544EU; // "RETN"
  }


  #endif


  /* Iniciar el menu si existe una aplicacion valida */
  BootVisual_Fail(RTC->BKP8R);
  Boot_JumpToMenu();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI4_Init(void)
{

  /* USER CODE BEGIN SPI4_Init 0 */

  /* USER CODE END SPI4_Init 0 */

  /* USER CODE BEGIN SPI4_Init 1 */

  /* USER CODE END SPI4_Init 1 */
  /* SPI4 parameter configuration*/
  hspi4.Instance = SPI4;
  hspi4.Init.Mode = SPI_MODE_MASTER;
  hspi4.Init.Direction = SPI_DIRECTION_2LINES;
  hspi4.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi4.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi4.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi4.Init.NSS = SPI_NSS_SOFT;
  hspi4.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_256;
  hspi4.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi4.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi4.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi4.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI4_Init 2 */

  /* USER CODE END SPI4_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(SD_CS_GPIO_Port, SD_CS_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin : SD_CS_Pin */
  GPIO_InitStruct.Pin = SD_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(SD_CS_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
