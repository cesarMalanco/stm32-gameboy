/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  ******************************************************************************
  */
/* USER CODE END Header */

#include "main.h"
#include "cmsis_os.h"

/* USER CODE BEGIN Includes */
#include "beat_lcd.h"
#include "beat_screens.h"
#include <stdio.h>
#include "stmpe811.h"
/* USER CODE END Includes */

/* USER CODE BEGIN PTD */

#define BONUS_CIRCLES          12U
#define BONUS_DURATION_MS      8000U
#define BONUS_TRIGGER_EVERY    5U
#define BONUS_HIT_POINTS       100U
#define BONUS_ALL_HIT_POINTS   800U

typedef struct
{
    uint16_t adc_x;
    uint16_t adc_y;
    uint8_t hit;
    uint8_t valid;
    uint16_t reserved;
} InputMessage;

typedef struct
{
    uint16_t cursor_x;
    uint16_t cursor_y;
    uint16_t target_x;
    uint16_t target_y;

    uint32_t score;

    uint16_t combo;
    uint16_t note_id;
    uint16_t approach_radius;
    uint16_t max_combo;

    uint16_t perfect_count;
    uint16_t good_count;
    uint16_t early_count;
    uint16_t miss_count;

    uint8_t hit;
    uint8_t feedback;
    uint8_t phase;
    uint8_t notes_done;

    uint16_t bonus_x[BONUS_CIRCLES];
    uint16_t bonus_y[BONUS_CIRCLES];

    uint16_t bonus_active_mask;
    uint16_t bonus_radius;
    uint16_t bonus_time_left_ms;

    uint8_t bonus_hits;
    uint8_t bonus_round;

} GameMessage;

typedef struct
{
    uint8_t resultado;
    uint8_t game_over;
    uint32_t instante_resultado;
} LedSharedState_t;

typedef enum
{
    GAME_MODE_NONE = 0,
    GAME_MODE_TOUCH_ONLY,
    GAME_MODE_JOYSTICK_BUTTON
} GameMode;

_Static_assert(sizeof(InputMessage) == 8,
               "InputQueue necesita mensajes de 8 bytes");

_Static_assert(sizeof(GameMessage) == 88,
               "GameQueue necesita mensajes de 88 bytes");

/* USER CODE END PTD */

/* USER CODE BEGIN PD */
#define RESULTS_IDLE       1U
#define RESULTS_RESTART    2U
#define RESULTS_EXIT       3U
#define EXIT_HOLD_MS       1000U
/* USER CODE END PD */

/* USER CODE BEGIN PM */
/* USER CODE END PM */

ADC_HandleTypeDef hadc1;
I2C_HandleTypeDef hi2c3;
LTDC_HandleTypeDef hltdc;
SPI_HandleTypeDef hspi5;
TIM_HandleTypeDef htim3;
SDRAM_HandleTypeDef hsdram2;

/* Definitions for InputTask */
osThreadId_t InputTaskHandle;

const osThreadAttr_t InputTask_attributes = {
    .name = "InputTask",
    .stack_size = 256 * 4,
    .priority = (osPriority_t)osPriorityNormal,
};

/* Definitions for RenderTask */
osThreadId_t RenderTaskHandle;

const osThreadAttr_t RenderTask_attributes = {
    .name = "RenderTask",
    .stack_size = 1024 * 4,
    .priority = (osPriority_t)osPriorityNormal,
};

/* Definitions for GameTask */
osThreadId_t GameTaskHandle;

const osThreadAttr_t GameTask_attributes = {
    .name = "GameTask",
    .stack_size = 512 * 4,
    .priority = (osPriority_t)osPriorityNormal,
};

/* Definitions for InputQueue */
osMessageQueueId_t InputQueueHandle;

const osMessageQueueAttr_t InputQueue_attributes = {
    .name = "InputQueue"
};

/* Definitions for GameQueue */
osMessageQueueId_t GameQueueHandle;

const osMessageQueueAttr_t GameQueue_attributes = {
    .name = "GameQueue"
};

/* Definitions for LedTimer */
osTimerId_t LedTimerHandle;

const osTimerAttr_t LedTimer_attributes = {
    .name = "LedTimer"
};

/* Definitions for GameStatusMutex */
osMutexId_t GameStatusMutexHandle;

const osMutexAttr_t GameStatusMutex_attributes = {
    .name = "GameStatusMutex"
};

/* Definitions for BonusReadySemaphore */
osSemaphoreId_t BonusReadySemaphoreHandle;

const osSemaphoreAttr_t BonusReadySemaphore_attributes = {
    .name = "BonusReadySemaphore"
};

/* USER CODE BEGIN PV */

volatile uint8_t sdram_ok = 0;
volatile uint16_t joy_x = 0;
volatile uint16_t joy_y = 0;
volatile uint8_t hit_pressed = 0;
volatile uint8_t adc_ok = 0;

static LedSharedState_t ledSharedState = {0};

static GameMode gameMode = GAME_MODE_NONE;
static uint8_t selectedMode = 0U;

/* USER CODE END PV */

void SystemClock_Config(void);

static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_FMC_Init(void);
static void MX_LTDC_Init(void);
static void MX_SPI5_Init(void);
static void MX_TIM3_Init(void);
static void MX_I2C3_Init(void);

void StartInputTask(void *argument);
void StartRenderTask(void *argument);
void StartGameTask(void *argument);
void LedTimerCallback(void *argument);

/* USER CODE BEGIN PFP */

static void Beat_DrawCover(void);
static void Beat_DrawInstructions(void);
static void Beat_DrawModeSelect(void);
static void Beat_RunMenu(void);

static uint8_t Beat_ReadTouch(uint16_t *x, uint16_t *y);

static void Beat_ExitToMenu(void);

/* USER CODE END PFP */

/* USER CODE BEGIN 0 */

static void BonusGenerateTargets(uint16_t *x,
                                 uint16_t *y,
                                 uint32_t seed)
{
    for (uint8_t i = 0; i < BONUS_CIRCLES; i++)
    {
        uint8_t overlap =
            (i == 3U || i == 7U || i == 11U);

        uint16_t best_x = 160U;
        uint16_t best_y = 120U;
        uint32_t best_distance = 0U;

        for (uint16_t attempt = 0; attempt < 250U; attempt++)
        {
            seed = seed * 1664525U + 1013904223U;
            uint16_t px = 30U + ((seed >> 8) % 261U);

            seed = seed * 1664525U + 1013904223U;
            uint16_t py = 68U + ((seed >> 8) % 117U);

            uint32_t nearest = 0xFFFFFFFFUL;
            uint8_t nearby = 0U;

            for (uint8_t j = 0; j < i; j++)
            {
                int32_t dx = (int32_t)px - x[j];
                int32_t dy = (int32_t)py - y[j];

                uint32_t d2 =
                    (uint32_t)(dx * dx + dy * dy);

                if (d2 < nearest)
                    nearest = d2;

                if (d2 < 40U * 40U)
                    nearby++;
            }

            if (nearest > best_distance)
            {
                best_distance = nearest;
                best_x = px;
                best_y = py;
            }

            if (overlap)
            {
                if (nearest >= 20U * 20U &&
                    nearest <= 32U * 32U &&
                    nearby <= 2U)
                {
                    best_x = px;
                    best_y = py;
                    break;
                }
            }
            else
            {
                if (nearest >= 33U * 33U)
                {
                    best_x = px;
                    best_y = py;
                    break;
                }
            }
        }

        x[i] = best_x;
        y[i] = best_y;
    }
}

static void SDRAM_Initialize(void)
{
    FMC_SDRAM_CommandTypeDef cmd = {0};

    cmd.CommandTarget = FMC_SDRAM_CMD_TARGET_BANK2;
    cmd.AutoRefreshNumber = 1;
    cmd.ModeRegisterDefinition = 0;

    cmd.CommandMode = FMC_SDRAM_CMD_CLK_ENABLE;

    if (HAL_SDRAM_SendCommand(&hsdram2, &cmd, 0xFFFF)
        != HAL_OK)
    {
        Error_Handler();
    }

    HAL_Delay(1);

    cmd.CommandMode = FMC_SDRAM_CMD_PALL;

    if (HAL_SDRAM_SendCommand(&hsdram2, &cmd, 0xFFFF)
        != HAL_OK)
    {
        Error_Handler();
    }

    cmd.CommandMode = FMC_SDRAM_CMD_AUTOREFRESH_MODE;
    cmd.AutoRefreshNumber = 4;

    if (HAL_SDRAM_SendCommand(&hsdram2, &cmd, 0xFFFF)
        != HAL_OK)
    {
        Error_Handler();
    }

    cmd.CommandMode = FMC_SDRAM_CMD_LOAD_MODE;
    cmd.AutoRefreshNumber = 1;
    cmd.ModeRegisterDefinition = 0x0230;

    if (HAL_SDRAM_SendCommand(&hsdram2, &cmd, 0xFFFF)
        != HAL_OK)
    {
        Error_Handler();
    }

    if (HAL_SDRAM_ProgramRefreshRate(&hsdram2, 1292)
        != HAL_OK)
    {
        Error_Handler();
    }
}

/* USER CODE END 0 */

int main(void)
{
    /* USER CODE BEGIN 1 */
	__enable_irq();
    /* USER CODE END 1 */

    HAL_Init();

    /* USER CODE BEGIN Init */
    /* USER CODE END Init */

    SystemClock_Config();

    /* USER CODE BEGIN SysInit */
    /* USER CODE END SysInit */

    MX_GPIO_Init();
    MX_ADC1_Init();
    MX_FMC_Init();
    MX_LTDC_Init();
    MX_SPI5_Init();
    MX_TIM3_Init();
    MX_I2C3_Init();

    /* USER CODE BEGIN 2 */

    volatile uint32_t *test =
        (volatile uint32_t *)0xD0050000;

    *test = 0xA5A55A5A;

    if (*test == 0xA5A55A5A)
    {
        sdram_ok = 1;
    }
    else
    {
        sdram_ok = 0;
        Error_Handler();
    }

    __NOP();

    /* Inicializar LCD */

    if (BeatLCD_Init(&hspi5) != HAL_OK)
    {
        Error_Handler();
    }

    /* Inicializar touch */

    if (STMPE811_Init() != HAL_OK)
    {
        Error_Handler();
    }

    /* Portada, instrucciones y selector */

    Beat_RunMenu();

    BeatLCD_Clear(BEAT_BLACK);

    /* USER CODE END 2 */

    osKernelInitialize();

    GameStatusMutexHandle =
        osMutexNew(&GameStatusMutex_attributes);

    /* USER CODE BEGIN RTOS_MUTEX */
    /* USER CODE END RTOS_MUTEX */

    BonusReadySemaphoreHandle =
        osSemaphoreNew(1, 0,
                       &BonusReadySemaphore_attributes);

    /* USER CODE BEGIN RTOS_SEMAPHORES */
    /* USER CODE END RTOS_SEMAPHORES */

    LedTimerHandle =
        osTimerNew(LedTimerCallback,
                   osTimerPeriodic,
                   NULL,
                   &LedTimer_attributes);

    /* USER CODE BEGIN RTOS_TIMERS */
    /* USER CODE END RTOS_TIMERS */

    InputQueueHandle =
        osMessageQueueNew(8, 8,
                          &InputQueue_attributes);

    GameQueueHandle =
        osMessageQueueNew(4, sizeof(GameMessage),
                          &GameQueue_attributes);

    /* USER CODE BEGIN RTOS_QUEUES */
    /* USER CODE END RTOS_QUEUES */

    InputTaskHandle =
        osThreadNew(StartInputTask,
                    NULL,
                    &InputTask_attributes);

    RenderTaskHandle =
        osThreadNew(StartRenderTask,
                    NULL,
                    &RenderTask_attributes);

    GameTaskHandle =
        osThreadNew(StartGameTask,
                    NULL,
                    &GameTask_attributes);

    /* USER CODE BEGIN RTOS_THREADS */
    /* USER CODE END RTOS_THREADS */

    /* USER CODE BEGIN RTOS_EVENTS */
    /* USER CODE END RTOS_EVENTS */

    osKernelStart();

    /* USER CODE BEGIN WHILE */

    while (1)
    {
        /* USER CODE END WHILE */

        /* USER CODE BEGIN 3 */
    }

    /* USER CODE END 3 */
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_RCC_PWR_CLK_ENABLE();

    __HAL_PWR_VOLTAGESCALING_CONFIG(
        PWR_REGULATOR_VOLTAGE_SCALE1);

    RCC_OscInitStruct.OscillatorType =
        RCC_OSCILLATORTYPE_HSI;

    RCC_OscInitStruct.HSIState = RCC_HSI_ON;

    RCC_OscInitStruct.HSICalibrationValue =
        RCC_HSICALIBRATION_DEFAULT;

    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLM = 16;
    RCC_OscInitStruct.PLL.PLLN = 336;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 4;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType =
        RCC_CLOCKTYPE_HCLK |
        RCC_CLOCKTYPE_SYSCLK |
        RCC_CLOCKTYPE_PCLK1 |
        RCC_CLOCKTYPE_PCLK2;

    RCC_ClkInitStruct.SYSCLKSource =
        RCC_SYSCLKSOURCE_PLLCLK;

    RCC_ClkInitStruct.AHBCLKDivider =
        RCC_SYSCLK_DIV1;

    RCC_ClkInitStruct.APB1CLKDivider =
        RCC_HCLK_DIV4;

    RCC_ClkInitStruct.APB2CLKDivider =
        RCC_HCLK_DIV2;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct,
                            FLASH_LATENCY_5) != HAL_OK)
    {
        Error_Handler();
    }
}

static void MX_ADC1_Init(void)
{
    /* USER CODE BEGIN ADC1_Init 0 */
    /* USER CODE END ADC1_Init 0 */

    ADC_ChannelConfTypeDef sConfig = {0};

    /* USER CODE BEGIN ADC1_Init 1 */
    /* USER CODE END ADC1_Init 1 */

    hadc1.Instance = ADC1;
    hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc1.Init.Resolution = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode = ENABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;

    hadc1.Init.ExternalTrigConvEdge =
        ADC_EXTERNALTRIGCONVEDGE_NONE;

    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 2;
    hadc1.Init.DMAContinuousRequests = DISABLE;
    hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;

    if (HAL_ADC_Init(&hadc1) != HAL_OK)
    {
        Error_Handler();
    }

    sConfig.Channel = ADC_CHANNEL_5;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_84CYCLES;

    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
    {
        Error_Handler();
    }

    sConfig.Channel = ADC_CHANNEL_13;
    sConfig.Rank = 2;

    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
    {
        Error_Handler();
    }

    /* USER CODE BEGIN ADC1_Init 2 */
    /* USER CODE END ADC1_Init 2 */
}

static void MX_I2C3_Init(void)
{
    /* USER CODE BEGIN I2C3_Init 0 */
    /* USER CODE END I2C3_Init 0 */

    /* USER CODE BEGIN I2C3_Init 1 */
    /* USER CODE END I2C3_Init 1 */

    hi2c3.Instance = I2C3;
    hi2c3.Init.ClockSpeed = 100000;
    hi2c3.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c3.Init.OwnAddress1 = 0;
    hi2c3.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c3.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c3.Init.OwnAddress2 = 0;
    hi2c3.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c3.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

    if (HAL_I2C_Init(&hi2c3) != HAL_OK)
    {
        Error_Handler();
    }

    if (HAL_I2CEx_ConfigAnalogFilter(
            &hi2c3, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
    {
        Error_Handler();
    }

    if (HAL_I2CEx_ConfigDigitalFilter(
            &hi2c3, 0) != HAL_OK)
    {
        Error_Handler();
    }

    /* USER CODE BEGIN I2C3_Init 2 */
    /* USER CODE END I2C3_Init 2 */
}

static void MX_LTDC_Init(void)
{
    /* USER CODE BEGIN LTDC_Init 0 */
    /* USER CODE END LTDC_Init 0 */

    LTDC_LayerCfgTypeDef pLayerCfg = {0};

    /* USER CODE BEGIN LTDC_Init 1 */
    /* USER CODE END LTDC_Init 1 */

    hltdc.Instance = LTDC;

    hltdc.Init.HSPolarity = LTDC_HSPOLARITY_AL;
    hltdc.Init.VSPolarity = LTDC_VSPOLARITY_AL;
    hltdc.Init.DEPolarity = LTDC_DEPOLARITY_AL;
    hltdc.Init.PCPolarity = LTDC_PCPOLARITY_IPC;

    hltdc.Init.HorizontalSync = 9;
    hltdc.Init.VerticalSync = 1;
    hltdc.Init.AccumulatedHBP = 29;
    hltdc.Init.AccumulatedVBP = 3;
    hltdc.Init.AccumulatedActiveW = 269;
    hltdc.Init.AccumulatedActiveH = 323;
    hltdc.Init.TotalWidth = 279;
    hltdc.Init.TotalHeigh = 327;

    hltdc.Init.Backcolor.Blue = 0;
    hltdc.Init.Backcolor.Green = 0;
    hltdc.Init.Backcolor.Red = 0;

    if (HAL_LTDC_Init(&hltdc) != HAL_OK)
    {
        Error_Handler();
    }

    pLayerCfg.WindowX0 = 0;
    pLayerCfg.WindowX1 = 240;
    pLayerCfg.WindowY0 = 0;
    pLayerCfg.WindowY1 = 320;

    pLayerCfg.PixelFormat = LTDC_PIXEL_FORMAT_ARGB8888;
    pLayerCfg.Alpha = 255;
    pLayerCfg.Alpha0 = 0;

    pLayerCfg.BlendingFactor1 =
        LTDC_BLENDING_FACTOR1_PAxCA;

    pLayerCfg.BlendingFactor2 =
        LTDC_BLENDING_FACTOR2_PAxCA;

    pLayerCfg.FBStartAdress = 0xD0000000;
    pLayerCfg.ImageWidth = 240;
    pLayerCfg.ImageHeight = 320;

    pLayerCfg.Backcolor.Blue = 0;
    pLayerCfg.Backcolor.Green = 0;
    pLayerCfg.Backcolor.Red = 0;

    if (HAL_LTDC_ConfigLayer(
            &hltdc, &pLayerCfg, 0) != HAL_OK)
    {
        Error_Handler();
    }

    /* USER CODE BEGIN LTDC_Init 2 */
    /* USER CODE END LTDC_Init 2 */
}

static void MX_SPI5_Init(void)
{
    /* USER CODE BEGIN SPI5_Init 0 */
    /* USER CODE END SPI5_Init 0 */

    /* USER CODE BEGIN SPI5_Init 1 */
    /* USER CODE END SPI5_Init 1 */

    hspi5.Instance = SPI5;
    hspi5.Init.Mode = SPI_MODE_MASTER;
    hspi5.Init.Direction = SPI_DIRECTION_2LINES;
    hspi5.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi5.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi5.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspi5.Init.NSS = SPI_NSS_SOFT;

    hspi5.Init.BaudRatePrescaler =
        SPI_BAUDRATEPRESCALER_16;

    hspi5.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi5.Init.TIMode = SPI_TIMODE_DISABLE;
    hspi5.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    hspi5.Init.CRCPolynomial = 10;

    if (HAL_SPI_Init(&hspi5) != HAL_OK)
    {
        Error_Handler();
    }

    /* USER CODE BEGIN SPI5_Init 2 */
    /* USER CODE END SPI5_Init 2 */
}

static void MX_TIM3_Init(void)
{
    /* USER CODE BEGIN TIM3_Init 0 */
    /* USER CODE END TIM3_Init 0 */

    TIM_ClockConfigTypeDef sClockSourceConfig = {0};
    TIM_MasterConfigTypeDef sMasterConfig = {0};
    TIM_OC_InitTypeDef sConfigOC = {0};

    /* USER CODE BEGIN TIM3_Init 1 */
    /* USER CODE END TIM3_Init 1 */

    htim3.Instance = TIM3;
    htim3.Init.Prescaler = 83;
    htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim3.Init.Period = 999;
    htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;

    htim3.Init.AutoReloadPreload =
        TIM_AUTORELOAD_PRELOAD_DISABLE;

    if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
    {
        Error_Handler();
    }

    sClockSourceConfig.ClockSource =
        TIM_CLOCKSOURCE_INTERNAL;

    if (HAL_TIM_ConfigClockSource(
            &htim3, &sClockSourceConfig) != HAL_OK)
    {
        Error_Handler();
    }

    if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
    {
        Error_Handler();
    }

    sMasterConfig.MasterOutputTrigger =
        TIM_TRGO_RESET;

    sMasterConfig.MasterSlaveMode =
        TIM_MASTERSLAVEMODE_DISABLE;

    if (HAL_TIMEx_MasterConfigSynchronization(
            &htim3, &sMasterConfig) != HAL_OK)
    {
        Error_Handler();
    }

    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 500;
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;

    if (HAL_TIM_PWM_ConfigChannel(
            &htim3, &sConfigOC,
            TIM_CHANNEL_3) != HAL_OK)
    {
        Error_Handler();
    }

    /* USER CODE BEGIN TIM3_Init 2 */
    /* USER CODE END TIM3_Init 2 */

    HAL_TIM_MspPostInit(&htim3);
}

static void MX_FMC_Init(void)
{
    /* USER CODE BEGIN FMC_Init 0 */
    /* USER CODE END FMC_Init 0 */

    FMC_SDRAM_TimingTypeDef SdramTiming = {0};

    /* USER CODE BEGIN FMC_Init 1 */
    /* USER CODE END FMC_Init 1 */

    hsdram2.Instance = FMC_SDRAM_DEVICE;

    hsdram2.Init.SDBank = FMC_SDRAM_BANK2;

    hsdram2.Init.ColumnBitsNumber =
        FMC_SDRAM_COLUMN_BITS_NUM_8;

    hsdram2.Init.RowBitsNumber =
        FMC_SDRAM_ROW_BITS_NUM_12;

    hsdram2.Init.MemoryDataWidth =
        FMC_SDRAM_MEM_BUS_WIDTH_16;

    hsdram2.Init.InternalBankNumber =
        FMC_SDRAM_INTERN_BANKS_NUM_4;

    hsdram2.Init.CASLatency =
        FMC_SDRAM_CAS_LATENCY_3;

    hsdram2.Init.WriteProtection =
        FMC_SDRAM_WRITE_PROTECTION_DISABLE;

    hsdram2.Init.SDClockPeriod =
        FMC_SDRAM_CLOCK_PERIOD_2;

    hsdram2.Init.ReadBurst =
        FMC_SDRAM_RBURST_DISABLE;

    hsdram2.Init.ReadPipeDelay =
        FMC_SDRAM_RPIPE_DELAY_1;

    SdramTiming.LoadToActiveDelay = 2;
    SdramTiming.ExitSelfRefreshDelay = 7;
    SdramTiming.SelfRefreshTime = 4;
    SdramTiming.RowCycleDelay = 7;
    SdramTiming.WriteRecoveryTime = 3;
    SdramTiming.RPDelay = 2;
    SdramTiming.RCDDelay = 2;

    if (HAL_SDRAM_Init(
            &hsdram2, &SdramTiming) != HAL_OK)
    {
        Error_Handler();
    }

    /* USER CODE BEGIN FMC_Init 2 */

    SDRAM_Initialize();

    /* USER CODE END FMC_Init 2 */
}

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* USER CODE BEGIN MX_GPIO_Init_1 */
    /* USER CODE END MX_GPIO_Init_1 */

    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();

    HAL_GPIO_WritePin(
        LCD_CS_GPIO_Port,
        LCD_CS_Pin,
        GPIO_PIN_SET);

    HAL_GPIO_WritePin(
        GPIOD,
        LCD_RDX_Pin | LCD_WRX_Pin,
        GPIO_PIN_RESET);

    HAL_GPIO_WritePin(
        GPIOG,
        LED_OK_Pin | LED_ERROR_Pin,
        GPIO_PIN_RESET);

    GPIO_InitStruct.Pin = BTN_HIT_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;

    HAL_GPIO_Init(
        BTN_HIT_GPIO_Port,
        &GPIO_InitStruct);

    GPIO_InitStruct.Pin = LCD_CS_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    HAL_GPIO_Init(
        LCD_CS_GPIO_Port,
        &GPIO_InitStruct);

    GPIO_InitStruct.Pin =
        LCD_RDX_Pin | LCD_WRX_Pin;

    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    GPIO_InitStruct.Pin =
        LED_OK_Pin | LED_ERROR_Pin;

    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

    /* USER CODE BEGIN MX_GPIO_Init_2 */

    /* Boton USER integrado: regresar al menu principal */

    GPIO_InitStruct.Pin = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;

    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
static void Beat_ExitToMenu(void)
{
    /* Detener buzzer */
    HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_3);

    /* Detener timer de LEDs */
    if (LedTimerHandle != NULL)
    {
        osTimerStop(LedTimerHandle);
    }

    /* Apagar LEDs */
    HAL_GPIO_WritePin(
        LED_OK_GPIO_Port,
        LED_OK_Pin,
        GPIO_PIN_RESET);

    HAL_GPIO_WritePin(
        LED_ERROR_GPIO_Port,
        LED_ERROR_Pin,
        GPIO_PIN_RESET);

    /* Reiniciar y regresar mediante bootloader */
    NVIC_SystemReset();
}
/* ==================== PORTADA ==================== */

static void Beat_DrawCover(void)
{
    BeatLCD_Image(beat_cover);

    BeatLCD_FillRect(
        100, 220, 120, 16,
        0xFF000000UL);

    BeatLCD_TextSmall(
        111, 223,
        "PRESS TO START",
        BEAT_WHITE);
}

/* ================= INSTRUCCIONES ================= */

static void Beat_DrawInstructions(void)
{
    BeatLCD_Image(beat_instructions);
}

/* ==================== MODOS ====================== */

static void Beat_DrawModeSelect(void)
{
    BeatLCD_Image(beat_mode_select);

    BeatLCD_FillRect(
        65, 4, 190, 42,
        0xFF000000UL);

    BeatLCD_Text(
        88, 5,
        "BEAT RUSH",
        BEAT_CYAN);

    BeatLCD_TextSmall(
        97, 33,
        "SELECCIONA UN MODO",
        BEAT_WHITE);

    BeatLCD_TextSmall(
        143, 140,
        "TOUCH",
        BEAT_WHITE);

    BeatLCD_TextSmall(
        104, 188,
        "JOYSTICK + BOTON",
        BEAT_WHITE);

    int16_t y =
        (selectedMode == 0U) ? 124 : 172;

    BeatLCD_FillRect(
        17, y, 286, 2, BEAT_WHITE);

    BeatLCD_FillRect(
        17, y + 40, 286, 2, BEAT_WHITE);

    BeatLCD_FillRect(
        17, y, 2, 42, BEAT_WHITE);

    BeatLCD_FillRect(
        301, y, 2, 42, BEAT_WHITE);
}

/* ===================== TOUCH ===================== */

static uint8_t Beat_ReadTouch(uint16_t *x,
                              uint16_t *y)
{
    uint16_t px = 0;
    uint16_t py = 0;
    uint8_t valid = 0;

    if (STMPE811_ReadPixel(&px, &py, &valid)
        != HAL_OK)
    {
        return 0U;
    }

    if (!valid || px > 239U || py > 319U)
    {
        return 0U;
    }

    *x = py;
    *y = 239U - px;

    return 1U;
}

/* ================= NAVEGACION ==================== */
static uint8_t Beat_UserExitPressed(void)
{
    static uint8_t pressed = 0U;
    static uint32_t pressTime = 0U;

    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET)
    {
        if (pressed == 0U)
        {
            pressed = 1U;
            pressTime = HAL_GetTick();
        }
        else if (pressed == 1U &&
                 (HAL_GetTick() - pressTime) >= 30U)
        {
            pressed = 2U;
            return 1U;
        }
    }
    else
    {
        pressed = 0U;
    }

    return 0U;
}
static void Beat_MenuBeep(uint32_t frequency,
                          uint32_t duration)
{
    uint32_t period = 1000000U / frequency;

    HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_3);

    __HAL_TIM_SET_AUTORELOAD(
        &htim3, period - 1U);

    __HAL_TIM_SET_COMPARE(
        &htim3, TIM_CHANNEL_3, period / 2U);

    __HAL_TIM_SET_COUNTER(&htim3, 0U);

    if (HAL_TIM_PWM_Start(
            &htim3, TIM_CHANNEL_3) == HAL_OK)
    {
        HAL_Delay(duration);

        HAL_TIM_PWM_Stop(
            &htim3, TIM_CHANNEL_3);
    }
}
static void Beat_RunMenu(void)
{
    uint8_t screen = 0U;
    uint8_t touchArmed = 0U;
    uint8_t joyLatched = 1U;

    uint8_t buttonRaw =
        (HAL_GPIO_ReadPin(
            BTN_HIT_GPIO_Port,
            BTN_HIT_Pin) == GPIO_PIN_RESET);

    uint8_t buttonStable = buttonRaw;
    uint32_t buttonSince = HAL_GetTick();

    selectedMode = 0U;

    Beat_DrawCover();

    while (1)
    {
    	/* Regresar al menu principal con el boton USER */
    	if (Beat_UserExitPressed())
    	{
    	    Beat_ExitToMenu();
    	}

        uint32_t now = HAL_GetTick();

        uint8_t buttonPressed = 0U;
        uint8_t touchPressed = 0U;

        uint16_t tx = 0;
        uint16_t ty = 0;

        /* Boton externo con antirrebote */

        uint8_t raw =
            (HAL_GPIO_ReadPin(
                BTN_HIT_GPIO_Port,
                BTN_HIT_Pin) == GPIO_PIN_RESET);

        if (raw != buttonRaw)
        {
            buttonRaw = raw;
            buttonSince = now;
        }

        if (buttonRaw != buttonStable &&
            (now - buttonSince) >= 25U)
        {
            buttonStable = buttonRaw;

            if (buttonStable)
            {
                buttonPressed = 1U;
            }
        }

        /* Detectar una sola pulsacion tactil */

        uint8_t touched = 0U;

        uint8_t touchOk =
            (STMPE811_IsTouched(&touched) == HAL_OK);

        if (touchOk)
        {
            if (!touched)
            {
                touchArmed = 1U;
            }
            else if (touchArmed &&
                     Beat_ReadTouch(&tx, &ty))
            {
                touchPressed = 1U;
                touchArmed = 0U;
            }
        }

        /* Portada */

        if (screen == 0U)
        {
            if (touchPressed || buttonPressed)
            {
                screen = 1U;
                Beat_DrawInstructions();

                Beat_MenuBeep(1500U, 100U);
            }
        }

        /* Instrucciones */

        else if (screen == 1U)
        {
            if (touchPressed || buttonPressed)
            {
                screen = 2U;
                selectedMode = 0U;
                joyLatched = 1U;

                Beat_DrawModeSelect();

                Beat_MenuBeep(1500U, 100U);
            }
        }

        /* Selector de modos */

        else if (screen == 2U)
        {
            uint8_t confirm = buttonPressed;

            /* Leer joystick vertical */

            if (HAL_ADC_Start(&hadc1) == HAL_OK)
            {
                if (HAL_ADC_PollForConversion(
                        &hadc1, 10U) == HAL_OK)
                {
                    (void)HAL_ADC_GetValue(&hadc1);

                    if (HAL_ADC_PollForConversion(
                            &hadc1, 10U) == HAL_OK)
                    {
                        uint32_t vertical =
                            HAL_ADC_GetValue(&hadc1);

                        uint8_t nextMode = selectedMode;

                        if (vertical >= 1600U &&
                            vertical <= 2450U)
                        {
                            joyLatched = 0U;
                        }
                        else if (!joyLatched)
                        {
                            nextMode =
                                (vertical < 1600U)
                                ? 0U : 1U;

                            joyLatched = 1U;
                        }

                        if (nextMode != selectedMode)
                        {
                            selectedMode = nextMode;
                            Beat_DrawModeSelect();

                            Beat_MenuBeep(1200U, 65U);
                        }
                    }
                }

                HAL_ADC_Stop(&hadc1);
            }

            /* Seleccion tactil */

            if (touchPressed &&
                tx >= 17U && tx <= 303U)
            {
                if (ty >= 124U && ty <= 166U)
                {
                    selectedMode = 0U;
                    confirm = 1U;
                }
                else if (ty >= 172U && ty <= 214U)
                {
                    selectedMode = 1U;
                    confirm = 1U;
                }
            }

            if (confirm)
            {
                Beat_DrawModeSelect();

                gameMode =
                    (selectedMode == 0U)
                    ? GAME_MODE_TOUCH_ONLY
                    : GAME_MODE_JOYSTICK_BUTTON;

                screen = 3U;

                Beat_MenuBeep(1800U, 120U);
            }
        }

        /* Esperar liberacion de controles */

        else if (screen == 3U)
        {
            if (touchOk && !touched &&
                !buttonRaw && !buttonStable)
            {
                return;
            }
        }

        HAL_Delay(5U);
    }
}

/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartInputTask */
/* USER CODE END Header_StartInputTask */

void StartInputTask(void *argument)
{
    /* USER CODE BEGIN 5 */

    uint16_t touch_x = 160U;
    uint16_t touch_y = 120U;
    uint8_t touchHeld = 0U;

    uint8_t buttonRaw = 0U;
    uint8_t buttonStable = 0U;
    uint32_t buttonSince = HAL_GetTick();

    /* Variables de Game Over */

    uint8_t resultsArmed = 0U;
    uint8_t resultsNeutral = 0U;
    uint8_t resultsButtonPending = 0U;
    uint8_t resultsTouchLatched = 0U;

    uint32_t resultsNeutralSince = 0U;
    uint32_t resultsButtonSince = 0U;

    for (;;)
    {
    	/* Salir al menu principal con el boton USER */
    	if (Beat_UserExitPressed())
    	{
    	    Beat_ExitToMenu();
    	}
        InputMessage msg = {0};

        msg.valid = 1U;

        uint8_t showResults = 0U;

        /* Consultar estado de Game Over */

        if (osMutexAcquire(
                GameStatusMutexHandle,
                osWaitForever) == osOK)
        {
            showResults = ledSharedState.game_over;

            osMutexRelease(GameStatusMutexHandle);
        }

        if (!showResults)
        {
            resultsArmed = 0U;
            resultsNeutral = 0U;
            resultsButtonPending = 0U;
            resultsTouchLatched = 0U;
        }

        /* ============ GAME OVER ============ */

        if (showResults)
        {
            uint32_t now = HAL_GetTick();

            msg.reserved = RESULTS_IDLE;
            msg.adc_x = 2048U;
            msg.adc_y = 2048U;

            /* Leer estado del touch */

            uint8_t touched = 0U;

            uint8_t touchOk =
                (STMPE811_IsTouched(&touched) == HAL_OK);

            if (touchOk)
                touchHeld = touched;

            /* Leer boton externo */

            uint8_t raw =
                (HAL_GPIO_ReadPin(
                    BTN_HIT_GPIO_Port,
                    BTN_HIT_Pin) == GPIO_PIN_RESET);

            if (raw != buttonRaw)
            {
                buttonRaw = raw;
                buttonSince = now;
            }

            if ((now - buttonSince) >= 25U)
            {
                buttonStable = buttonRaw;
            }

            /* Esperar liberacion inicial */

            if (resultsArmed == 0U)
            {
                if (touchOk && !touched &&
                    !buttonRaw && !buttonStable)
                {
                    if (!resultsNeutral)
                    {
                        resultsNeutral = 1U;
                        resultsNeutralSince = now;
                    }

                    if ((now - resultsNeutralSince) >= 25U)
                    {
                        resultsArmed = 1U;
                    }
                }
                else
                {
                    resultsNeutral = 0U;
                }
            }

            /* Detectar pulsacion fisica */

            if (resultsArmed == 1U)
            {
                if (buttonStable &&
                    !resultsButtonPending)
                {
                    resultsButtonPending = 1U;
                    resultsButtonSince = buttonSince;
                }

                /* Ejecutar accion al soltar */

                if (!buttonStable &&
                    resultsButtonPending)
                {
                    uint32_t duration =
                        buttonSince - resultsButtonSince;

                    resultsButtonPending = 0U;

                    if (duration >= EXIT_HOLD_MS)
                    {
                        msg.reserved = RESULTS_EXIT;
                    }
                    else
                    {
                        msg.reserved = RESULTS_RESTART;
                    }

                    msg.hit = 1U;
                    resultsArmed = 2U;
                }
            }

            /* Detectar botones tactiles */

            if (touchOk)
            {
                if (!touched)
                {
                    resultsTouchLatched = 0U;
                }
                else
                {
                    uint16_t tx = 0U;
                    uint16_t ty = 0U;

                    if (Beat_ReadTouch(&tx, &ty) &&
                        !resultsTouchLatched)
                    {
                        resultsTouchLatched = 1U;

                        if (resultsArmed == 1U &&
                            !buttonRaw &&
                            !buttonStable &&
                            !resultsButtonPending)
                        {
                            /* RESTART */

                            if (tx >= 10U && tx < 155U &&
                                ty >= 199U && ty < 232U)
                            {
                                msg.reserved =
                                    RESULTS_RESTART;

                                msg.hit = 1U;
                                resultsArmed = 2U;
                            }

                            /* EXIT */

                            else if (tx >= 165U &&
                                     tx < 310U &&
                                     ty >= 199U &&
                                     ty < 232U)
                            {
                                msg.reserved =
                                    RESULTS_EXIT;

                                msg.hit = 1U;
                                resultsArmed = 2U;
                            }
                        }
                    }
                }
            }
        }

        /* ============ MODO TOUCH ============ */

        else if (gameMode == GAME_MODE_TOUCH_ONLY)
        {
            uint8_t touched = 0U;

            if (STMPE811_IsTouched(&touched) == HAL_OK)
            {
                if (!touched)
                {
                    touchHeld = 0U;
                }
                else if (!touchHeld)
                {
                    if (Beat_ReadTouch(&touch_x, &touch_y))
                    {
                        touchHeld = 1U;
                    }
                }
            }

            msg.adc_x = touch_x;
            msg.adc_y = touch_y;
            msg.hit = touchHeld;
        }

        /* ======== JOYSTICK + BOTON ========== */

        else if (gameMode == GAME_MODE_JOYSTICK_BUTTON)
        {
            adc_ok = 0U;

            if (HAL_ADC_Start(&hadc1) == HAL_OK)
            {
                if (HAL_ADC_PollForConversion(
                        &hadc1, 10U) == HAL_OK)
                {
                    uint16_t x = HAL_ADC_GetValue(&hadc1);

                    if (HAL_ADC_PollForConversion(
                            &hadc1, 10U) == HAL_OK)
                    {
                        joy_x = x;
                        joy_y = HAL_ADC_GetValue(&hadc1);

                        adc_ok = 1U;
                    }
                }

                HAL_ADC_Stop(&hadc1);
            }

            /* Antirrebote del boton */

            uint32_t now = HAL_GetTick();

            uint8_t raw =
                (HAL_GPIO_ReadPin(
                    BTN_HIT_GPIO_Port,
                    BTN_HIT_Pin) == GPIO_PIN_RESET);

            if (raw != buttonRaw)
            {
                buttonRaw = raw;
                buttonSince = now;
            }

            if ((now - buttonSince) >= 25U)
            {
                buttonStable = buttonRaw;
            }

            hit_pressed = buttonStable;

            msg.adc_x = adc_ok ? joy_x : 2048U;
            msg.adc_y = adc_ok ? joy_y : 2048U;
            msg.hit = hit_pressed;
        }

        /* Enviar mensaje a GameTask */

        osMessageQueuePut(
            InputQueueHandle,
            &msg,
            0,
            osWaitForever);

        osDelay(20U);
    }

    /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_StartRenderTask */
/* USER CODE END Header_StartRenderTask */

void StartRenderTask(void *argument)
{
    /* USER CODE BEGIN StartRenderTask */

    GameMessage frame = {0};

    int16_t previous_x = -1;
    int16_t previous_y = -1;

    int16_t previous_target_x = -1;
    int16_t previous_target_y = -1;

    uint8_t previous_hit = 0;
    uint16_t previous_note_id = 65535;
    uint16_t previous_ring_radius = 0;

    uint8_t previous_feedback = 255;
    uint8_t previous_phase = 255;

    uint16_t previous_bonus_mask = 0xFFFFU;
    uint16_t previous_bonus_radius = 0xFFFFU;
    uint16_t previous_bonus_tenth = 0xFFFFU;

    char text[32];

    for (;;)
    {
        if (osMessageQueueGet(
                GameQueueHandle,
                &frame,
                NULL,
                osWaitForever) != osOK)
        {
            continue;
        }

        /* Conservar el cuadro grafico mas reciente */

        while (osMessageQueueGet(
                   GameQueueHandle,
                   &frame,
                   NULL, 0) == osOK)
        {
        }

        /* ========== PREPARAR BONUS RUSH ========== */

        if (frame.phase == 2U)
        {
            if (previous_phase != 2U)
            {
                BeatLCD_Clear(BEAT_BLACK);

                BeatLCD_Text(
                    80, 2,
                    "BONUS RUSH",
                    BEAT_YELLOW);

                for (uint8_t i = 0;
                     i < BONUS_CIRCLES; i++)
                {
                    BeatLCD_Circle(
                        frame.bonus_x[i],
                        frame.bonus_y[i],
                        12,
                        BEAT_PINK);
                }

                osSemaphoreRelease(
                    BonusReadySemaphoreHandle);
            }

            previous_phase = 2U;

            continue;
        }

        /* ============ BONUS RUSH ACTIVO ========== */

        if (frame.phase == 3U)
        {
            uint16_t tenth =
                frame.bonus_time_left_ms / 100U;

            if (previous_phase == 3U &&
                previous_x == (int16_t)frame.cursor_x &&
                previous_y == (int16_t)frame.cursor_y &&
                previous_hit == frame.hit &&
                previous_bonus_mask ==
                    frame.bonus_active_mask &&
                previous_bonus_radius ==
                    frame.bonus_radius &&
                previous_bonus_tenth == tenth)
            {
                continue;
            }

            /* Actualizar SCORE y HITS */

            if (previous_phase != 3U ||
                previous_bonus_mask !=
                    frame.bonus_active_mask)
            {
                BeatLCD_FillRect(
                    0, 30, 125, 14,
                    BEAT_BLACK);

                snprintf(
                    text, sizeof(text),
                    "SCORE: %lu",
                    (unsigned long)frame.score);

                BeatLCD_TextSmall(
                    8, 32,
                    text,
                    BEAT_WHITE);

                BeatLCD_FillRect(
                    240, 30, 80, 14,
                    BEAT_BLACK);

                snprintf(
                    text, sizeof(text),
                    "H:%u/12",
                    (unsigned int)frame.bonus_hits);

                BeatLCD_TextSmall(
                    248, 32,
                    text,
                    BEAT_CYAN);
            }

            /* Actualizar TIME */

            if (previous_phase != 3U ||
                previous_bonus_tenth != tenth)
            {
                BeatLCD_FillRect(
                    125, 30, 115, 14,
                    BEAT_BLACK);

                snprintf(
                    text, sizeof(text),
                    "T:%u.%u",
                    (unsigned int)
                        (frame.bonus_time_left_ms / 1000U),
                    (unsigned int)
                        ((frame.bonus_time_left_ms / 100U)
                            % 10U));

                BeatLCD_TextSmall(
                    132, 32,
                    text,
                    BEAT_YELLOW);
            }

            /* Limpiar zona del bonus */

            if (previous_phase != 3U)
            {
                BeatLCD_FillRect(
                    0, 44, 320, 196,
                    BEAT_BLACK);
            }
            else
            {
                /* Borrar cursor solo en modo joystick */

                if (gameMode == GAME_MODE_JOYSTICK_BUTTON &&
                    previous_x >= 0 &&
                    previous_y >= 0)
                {
                    BeatLCD_FillRect(
                        previous_x - 4,
                        previous_y - 4,
                        9, 9,
                        BEAT_BLACK);
                }

                /* Borrar anillos anteriores */

                if (previous_bonus_radius !=
                        frame.bonus_radius ||
                    previous_bonus_mask !=
                        frame.bonus_active_mask)
                {
                    for (uint8_t i = 0;
                         i < BONUS_CIRCLES; i++)
                    {
                        if ((previous_bonus_mask &
                             (1U << i)) == 0U)
                        {
                            continue;
                        }

                        BeatLCD_Circle(
                            frame.bonus_x[i],
                            frame.bonus_y[i],
                            12,
                            BEAT_BLACK);

                        BeatLCD_Circle(
                            frame.bonus_x[i],
                            frame.bonus_y[i],
                            previous_bonus_radius,
                            BEAT_BLACK);
                    }
                }
            }

            /* Dibujar circulos activos */

            for (uint8_t i = 0;
                 i < BONUS_CIRCLES; i++)
            {
                if ((frame.bonus_active_mask &
                     (1U << i)) == 0U)
                {
                    continue;
                }

                BeatLCD_Circle(
                    frame.bonus_x[i],
                    frame.bonus_y[i],
                    12,
                    BEAT_PINK);

                BeatLCD_Circle(
                    frame.bonus_x[i],
                    frame.bonus_y[i],
                    frame.bonus_radius,
                    BEAT_CYAN);
            }

            /* Dibujar cursor solo en modo joystick */

            if (gameMode == GAME_MODE_JOYSTICK_BUTTON)
            {
                BeatLCD_FillRect(
                    (int16_t)frame.cursor_x - 4,
                    (int16_t)frame.cursor_y - 4,
                    9, 9,
                    frame.hit
                        ? BEAT_YELLOW : BEAT_WHITE);
            }

            /* Guardar referencias graficas del bonus */

            previous_x = frame.cursor_x;
            previous_y = frame.cursor_y;
            previous_hit = frame.hit;

            previous_bonus_mask =
                frame.bonus_active_mask;

            previous_bonus_radius =
                frame.bonus_radius;

            previous_bonus_tenth = tenth;
            previous_phase = 3U;

            continue;
        }

        /* ============= GAME OVER ================ */

        if (frame.phase == 1)
        {
            if (previous_phase != 1)
            {
                BeatLCD_Clear(BEAT_BLACK);

                BeatLCD_Text(
                    88, 8,
                    "GAME OVER",
                    BEAT_WHITE);

                snprintf(
                    text, sizeof(text),
                    "SCORE: %lu",
                    (unsigned long)frame.score);

                BeatLCD_Text(
                    8, 45,
                    text,
                    BEAT_WHITE);

                snprintf(
                    text, sizeof(text),
                    "MAX COMBO: %u",
                    (unsigned int)frame.max_combo);

                BeatLCD_Text(
                    8, 76,
                    text,
                    BEAT_CYAN);

                snprintf(
                    text, sizeof(text),
                    "PERFECT: %u",
                    (unsigned int)frame.perfect_count);

                BeatLCD_TextSmall(
                    8, 112,
                    text,
                    BEAT_YELLOW);

                snprintf(
                    text, sizeof(text),
                    "GOOD: %u",
                    (unsigned int)frame.good_count);

                BeatLCD_TextSmall(
                    168, 112,
                    text,
                    BEAT_CYAN);

                snprintf(
                    text, sizeof(text),
                    "EARLY: %u",
                    (unsigned int)frame.early_count);

                BeatLCD_TextSmall(
                    8, 151,
                    text,
                    BEAT_WHITE);

                snprintf(
                    text, sizeof(text),
                    "MISS: %u",
                    (unsigned int)frame.miss_count);

                BeatLCD_TextSmall(
                    168, 151,
                    text,
                    BEAT_PINK);

                BeatLCD_FillRect(
                    10, 190, 300, 3,
                    BEAT_PINK);

                /* Boton RESTART */

                BeatLCD_FillRect(10, 199, 145, 33, BEAT_CYAN);
                BeatLCD_FillRect(12, 201, 141, 29, BEAT_BLACK);

                BeatLCD_TextSmall(
                    58, 204, "RESTART", BEAT_WHITE);

                BeatLCD_TextSmall(
                    34, 218, "PULSAR BOTON", BEAT_CYAN);

                /* Boton EXIT */

                BeatLCD_FillRect(165, 199, 145, 33, BEAT_PINK);
                BeatLCD_FillRect(167, 201, 141, 29, BEAT_BLACK);

                BeatLCD_TextSmall(
                    223, 204, "EXIT", BEAT_WHITE);

                BeatLCD_TextSmall(
                    184, 218, "MANTENER BOTON", BEAT_PINK);
            }

            previous_phase = 1;

            continue;
        }

        /* ========== RESTAURAR PARTIDA ============ */

        if (previous_phase == 1U ||
            previous_phase == 2U ||
            previous_phase == 3U)
        {
            BeatLCD_Clear(BEAT_BLACK);

            previous_x = -1;
            previous_y = -1;

            previous_target_x = -1;
            previous_target_y = -1;

            previous_hit = 0;
            previous_note_id = 65535;
            previous_ring_radius = 0;
            previous_feedback = 255;
        }

        previous_phase = 0;

        uint8_t new_note =
            (frame.note_id != previous_note_id);

        uint8_t ring_changed =
            (frame.approach_radius !=
             previous_ring_radius);

        uint8_t feedback_changed =
            (frame.feedback != previous_feedback);

        if (!new_note &&
            !ring_changed &&
            !feedback_changed &&
            previous_x == frame.cursor_x &&
            previous_y == frame.cursor_y &&
            previous_hit == frame.hit)
        {
            continue;
        }

        /* Borrar cursor anterior solo en modo joystick */

        if (gameMode == GAME_MODE_JOYSTICK_BUTTON &&
            previous_x >= 0)
        {
            BeatLCD_FillRect(
                previous_x - 4,
                previous_y - 4,
                9, 9,
                BEAT_BLACK);
        }

        /* ============= NUEVA NOTA =============== */

        if (new_note)
        {
            if (previous_target_x >= 0 &&
                previous_target_y >= 0)
            {
                BeatLCD_FillRect(
                    previous_target_x - 53,
                    previous_target_y - 53,
                    107, 107,
                    BEAT_BLACK);
            }

            BeatLCD_FillRect(
                0, 0, 320, 28,
                BEAT_BLACK);

            snprintf(
                text, sizeof(text),
                "SCORE: %lu",
                (unsigned long)frame.score);

            BeatLCD_TextSmall(
                10, 8,
                text,
                BEAT_WHITE);

            snprintf(
                text, sizeof(text),
                "COMBO: %u",
                (unsigned int)frame.combo);

            BeatLCD_TextSmall(
                230, 8,
                text,
                BEAT_CYAN);
        }
        else if (ring_changed &&
                 previous_ring_radius > 0)
        {
            BeatLCD_Circle(
                frame.target_x,
                frame.target_y,
                previous_ring_radius,
                BEAT_BLACK);
        }

        /* =========== TEXTO DE PRECISION ========= */

        if (feedback_changed)
        {
            BeatLCD_FillRect(
                0, 214, 320, 26,
                BEAT_BLACK);

            switch (frame.feedback)
            {
                case 1:

                    BeatLCD_Text(
                        96, 214,
                        "PERFECT!",
                        BEAT_YELLOW);

                    break;

                case 2:

                    BeatLCD_Text(
                        120, 214,
                        "GOOD!",
                        BEAT_CYAN);

                    break;

                case 3:

                    BeatLCD_Text(
                        120, 214,
                        "MISS!",
                        BEAT_PINK);

                    break;

                case 4:

                    BeatLCD_Text(
                        112, 214,
                        "EARLY!",
                        BEAT_WHITE);

                    break;

                default:
                    break;
            }
        }

        /* Dibujar circulo objetivo */

        BeatLCD_Circle(
            frame.target_x,
            frame.target_y,
            30,
            BEAT_PINK);

        /* Dibujar anillo de aproximacion */

        BeatLCD_Circle(
            frame.target_x,
            frame.target_y,
            frame.approach_radius,
            BEAT_CYAN);

        /* Dibujar cursor solo en modo joystick */

        if (gameMode == GAME_MODE_JOYSTICK_BUTTON)
        {
            uint32_t cursor_color =
                frame.hit
                    ? BEAT_YELLOW : BEAT_WHITE;

            BeatLCD_FillRect(
                (int16_t)frame.cursor_x - 4,
                (int16_t)frame.cursor_y - 4,
                9, 9,
                cursor_color);
        }

        /* Guardar referencias graficas */

        previous_x = frame.cursor_x;
        previous_y = frame.cursor_y;
        previous_hit = frame.hit;

        previous_target_x = frame.target_x;
        previous_target_y = frame.target_y;

        previous_note_id = frame.note_id;
        previous_ring_radius = frame.approach_radius;
        previous_feedback = frame.feedback;
    }

    /* USER CODE END StartRenderTask */
}

/* USER CODE BEGIN Header_StartGameTask */
/* USER CODE END Header_StartGameTask */

void StartGameTask(void *argument)
{
    /* USER CODE BEGIN StartGameTask */

    InputMessage input = {0};

    /* Coordenadas horizontales */

    const uint16_t note_x[6] = {
        160, 70, 250, 110, 245, 65
    };

    const uint16_t note_y[6] = {
        120, 90, 150, 155, 90, 150
    };

    int32_t pos_x = 160;
    int32_t pos_y = 120;

    uint8_t note_index = 0;
    uint8_t last_hit = 0;

    uint32_t score = 0;
    uint16_t combo = 0;
    uint16_t note_id = 0;

    uint32_t note_started =
        osKernelGetTickCount();

    const uint32_t note_timeout_ms = 2500U;

    uint8_t feedback = 0;
    uint32_t feedback_started = 0;

    uint8_t sound_playing = 0;
    uint32_t sound_started = 0;
    uint32_t sound_duration = 0;

    uint8_t game_over = 0;
    uint8_t notes_done = 0;

    uint16_t max_combo = 0;

    uint16_t bonus_x[BONUS_CIRCLES] = {0};
    uint16_t bonus_y[BONUS_CIRCLES] = {0};

    BonusGenerateTargets(
        bonus_x,
        bonus_y,
        osKernelGetTickCount());

    uint16_t perfect_count = 0;
    uint16_t good_count = 0;
    uint16_t early_count = 0;
    uint16_t miss_count = 0;

    uint8_t bonus_round = 0;

    uint8_t bonus_phase = 0;
    uint32_t bonus_started = 0;

    uint16_t bonus_active_mask = 0U;
    uint8_t bonus_hits = 0U;

    if (GameStatusMutexHandle == NULL ||
        LedTimerHandle == NULL)
    {
        Error_Handler();
    }

    if (osTimerStart(LedTimerHandle, 100U)
        != osOK)
    {
        Error_Handler();
    }

    for (;;)
    {
        /* Procesar entradas en orden */

        if (osMessageQueueGet(
                InputQueueHandle,
                &input,
                NULL,
                osWaitForever) != osOK)
        {
            continue;
        }

        /* Validar mensaje recibido */

        if (!input.valid)
        {
            continue;
        }

        /* Ignorar mensajes pendientes de Game Over */

        if (input.reserved && !game_over)
        {
            continue;
        }

        /* ================= MODO TOUCH ============ */

        if (gameMode == GAME_MODE_TOUCH_ONLY)
        {
            if (input.hit)
            {
                pos_x = input.adc_x;
                pos_y = input.adc_y;
            }
        }

        /* ============ JOYSTICK + BOTON ============ */

        else if (gameMode == GAME_MODE_JOYSTICK_BUTTON)
        {
            int32_t dx =
                (int32_t)input.adc_x - 2048;

            int32_t dy =
                (int32_t)input.adc_y - 2048;

            if (dx > -240 && dx < 240)
                dx = 0;
            else
                dx /= 450;

            if (dy > -240 && dy < 240)
                dy = 0;
            else
                dy /= 450;

            pos_x += dx;
            pos_y += dy;

            if (pos_x < 8)
                pos_x = 8;

            if (pos_x > 311)
                pos_x = 311;

            if (pos_y < 48)
                pos_y = 48;

            if (pos_y > 207)
                pos_y = 207;
        }

        uint32_t now =
            osKernelGetTickCount();

        uint32_t elapsed =
            now - note_started;

        uint8_t sound_event = 0;

        /* Ocultar mensaje de precision */

        if (feedback != 0 &&
            (now - feedback_started) >= 600U)
        {
            feedback = 0;
        }

        /* ============= GAME OVER ================ */

        if (game_over)
        {
            /* Regresar al menu principal */

            if (input.reserved == RESULTS_EXIT)
            {
                Beat_ExitToMenu();
            }

            /* Reiniciar partida */

            if (input.reserved == RESULTS_RESTART)
            {
                game_over = 0;
                notes_done = 0;

                bonus_round = 0;
                bonus_phase = 0U;
                bonus_started = 0U;
                bonus_active_mask = 0U;
                bonus_hits = 0U;

                score = 0;
                combo = 0;
                max_combo = 0;

                perfect_count = 0;
                good_count = 0;
                early_count = 0;
                miss_count = 0;

                note_index = 0;
                note_id++;

                pos_x = 160;
                pos_y = 120;

                note_started = now;
                elapsed = 0;
                feedback = 0;

                HAL_TIM_PWM_Stop(
                    &htim3,
                    TIM_CHANNEL_3);

                sound_playing = 0;
            }
        }

        /* =========== PREPARAR BONUS ============== */

        else if (bonus_phase == 2U)
        {
            if (osSemaphoreAcquire(
                    BonusReadySemaphoreHandle,
                    0U) == osOK)
            {
                bonus_started = now;
                bonus_phase = 3U;
            }
        }

        /* ============ BONUS ACTIVO =============== */

        else if (bonus_phase == 3U)
        {
            if ((now - bonus_started)
                >= BONUS_DURATION_MS)
            {
                bonus_phase = 0U;
                note_started = now;
                elapsed = 0U;
            }
            else if (input.hit && !last_hit)
            {
                int8_t nearest = -1;

                int32_t best_distance =
                    18 * 18 + 1;

                for (uint8_t i = 0;
                     i < BONUS_CIRCLES; i++)
                {
                    uint16_t bit =
                        (uint16_t)(1U << i);

                    if ((bonus_active_mask & bit)
                        == 0U)
                    {
                        continue;
                    }

                    int32_t dx =
                        pos_x - (int32_t)bonus_x[i];

                    int32_t dy =
                        pos_y - (int32_t)bonus_y[i];

                    int32_t distance =
                        dx * dx + dy * dy;

                    if (distance < best_distance)
                    {
                        best_distance = distance;
                        nearest = (int8_t)i;
                    }
                }

                if (nearest >= 0)
                {
                    uint16_t bit =
                        (uint16_t)
                        (1U << (uint8_t)nearest);

                    bonus_active_mask &=
                        (uint16_t)(~bit);

                    bonus_hits++;

                    score += BONUS_HIT_POINTS;

                    if (bonus_hits == BONUS_CIRCLES)
                    {
                        score += BONUS_ALL_HIT_POINTS;

                        bonus_phase = 0U;
                        note_started = now;
                        elapsed = 0U;
                    }
                }
            }
        }

        /* =========== TIEMPO AGOTADO ============== */

        else if (elapsed >= note_timeout_ms)
        {
            combo = 0;
            miss_count++;
            notes_done++;

            feedback = 3;
            sound_event = 3;

            feedback_started = now;

            note_index =
                (note_index + 1) % 6;

            note_id++;

            note_started = now;
            elapsed = 0;
        }

        /* ============ EVALUAR NOTA =============== */

        else if (input.hit && !last_hit)
        {
            int32_t distance_x =
                pos_x - note_x[note_index];

            int32_t distance_y =
                pos_y - note_y[note_index];

            int32_t distance_squared =
                distance_x * distance_x +
                distance_y * distance_y;

            if (distance_squared <= 30 * 30)
            {
                uint8_t advance_note = 0;

                if (elapsed >= 2100U)
                {
                    /* PERFECT */

                    score += 300;
                    combo++;
                    perfect_count++;

                    if (combo > max_combo)
                    {
                        max_combo = combo;
                    }

                    feedback = 1;
                    sound_event = 1;
                    advance_note = 1;
                }
                else if (elapsed >= 1400U)
                {
                    /* GOOD */

                    score += 100;
                    combo++;
                    good_count++;

                    if (combo > max_combo)
                    {
                        max_combo = combo;
                    }

                    feedback = 2;
                    sound_event = 2;
                    advance_note = 1;
                }
                else
                {
                    /* EARLY */

                    feedback = 4;
                    sound_event = 4;
                    combo = 0;
                    early_count++;
                    advance_note = 1;
                }

                feedback_started = now;

                if (advance_note)
                {
                    notes_done++;

                    note_index =
                        (note_index + 1) % 6;

                    note_id++;

                    note_started = now;
                    elapsed = 0;
                }
            }
        }

        last_hit = input.hit;

        /* Activar BONUS RUSH cada 5 notas */

        if (notes_done > 0U &&
            (notes_done % BONUS_TRIGGER_EVERY)
                == 0U &&
            bonus_round <
                (notes_done / BONUS_TRIGGER_EVERY))
        {
            bonus_round++;

            BonusGenerateTargets(
                bonus_x,
                bonus_y,
                now);

            bonus_active_mask =
                (uint16_t)
                ((1UL << BONUS_CIRCLES) - 1UL);

            bonus_hits = 0U;
            bonus_phase = 2U;
        }

        /* Terminar despues de 20 notas */

        if (notes_done >= 20U &&
            bonus_phase == 0U &&
            bonus_round >= 4U)
        {
            game_over = 1U;
        }

        /* =============== MUTEX =================== */

        if (osMutexAcquire(
                GameStatusMutexHandle,
                osWaitForever) == osOK)
        {
            if (sound_event != 0U)
            {
                ledSharedState.resultado =
                    sound_event;

                ledSharedState.instante_resultado =
                    now;
            }

            ledSharedState.game_over = game_over;

            osMutexRelease(
                GameStatusMutexHandle);
        }

        /* ============== BUZZER =================== */

        if (sound_playing &&
            (now - sound_started) >= sound_duration)
        {
            HAL_TIM_PWM_Stop(
                &htim3,
                TIM_CHANNEL_3);

            sound_playing = 0;
        }

        if (sound_event != 0)
        {
            uint32_t frequency = 1000;
            uint32_t duration = 100;

            switch (sound_event)
            {
                case 1:

                    frequency = 1500;
                    duration = 90;

                    break;

                case 2:

                    frequency = 1000;
                    duration = 130;

                    break;

                case 3:

                    frequency = 300;
                    duration = 220;

                    break;

                case 4:

                    frequency = 550;
                    duration = 180;

                    break;
            }

            uint32_t period =
                1000000U / frequency;

            HAL_TIM_PWM_Stop(
                &htim3,
                TIM_CHANNEL_3);

            __HAL_TIM_SET_AUTORELOAD(
                &htim3,
                period - 1U);

            __HAL_TIM_SET_COMPARE(
                &htim3,
                TIM_CHANNEL_3,
                period / 2U);

            __HAL_TIM_SET_COUNTER(
                &htim3, 0);

            if (HAL_TIM_PWM_Start(
                    &htim3,
                    TIM_CHANNEL_3) == HAL_OK)
            {
                sound_playing = 1;
                sound_started = now;
                sound_duration = duration;
            }
            else
            {
                sound_playing = 0;
            }
        }

        /* ============ GAME MESSAGE ============== */

        GameMessage frame = {0};

        frame.cursor_x = (uint16_t)pos_x;
        frame.cursor_y = (uint16_t)pos_y;

        frame.target_x = note_x[note_index];
        frame.target_y = note_y[note_index];

        frame.score = score;
        frame.combo = combo;
        frame.note_id = note_id;

        frame.hit = input.hit;
        frame.feedback = feedback;

        frame.max_combo = max_combo;

        frame.perfect_count = perfect_count;
        frame.good_count = good_count;
        frame.early_count = early_count;
        frame.miss_count = miss_count;

        frame.phase =
            game_over ? 1U : bonus_phase;

        frame.notes_done = notes_done;

        frame.bonus_round = bonus_round;

        frame.bonus_active_mask =
            bonus_active_mask;

        frame.bonus_hits = bonus_hits;

        uint32_t bonus_elapsed = 0U;

        if (bonus_phase == 3U)
        {
            bonus_elapsed =
                now - bonus_started;

            if (bonus_elapsed > BONUS_DURATION_MS)
            {
                bonus_elapsed = BONUS_DURATION_MS;
            }
        }

        frame.bonus_time_left_ms =
            (uint16_t)
            (BONUS_DURATION_MS - bonus_elapsed);

        frame.bonus_radius =
            (uint16_t)
            (23U -
             (bonus_elapsed * 9U) /
             BONUS_DURATION_MS);

        for (uint8_t i = 0;
             i < BONUS_CIRCLES; i++)
        {
            frame.bonus_x[i] = bonus_x[i];
            frame.bonus_y[i] = bonus_y[i];
        }

        frame.approach_radius =
            52U -
            (uint16_t)
            ((elapsed * 20U) / note_timeout_ms);

        osMessageQueuePut(
            GameQueueHandle,
            &frame,
            0, 0);
    }

    /* USER CODE END StartGameTask */
}

/* ==================== LED TIMER ================== */

void LedTimerCallback(void *argument)
{
    /* USER CODE BEGIN LedTimerCallback */

    (void)argument;

    LedSharedState_t estado;

    if (osMutexAcquire(
            GameStatusMutexHandle,
            0U) != osOK)
    {
        return;
    }

    estado = ledSharedState;

    osMutexRelease(
        GameStatusMutexHandle);

    uint32_t ahora =
        osKernelGetTickCount();

    GPIO_PinState verde = GPIO_PIN_RESET;
    GPIO_PinState rojo = GPIO_PIN_RESET;

    if (estado.resultado != 0U &&
        (uint32_t)
        (ahora - estado.instante_resultado) < 600U)
    {
        if (estado.resultado == 1U ||
            estado.resultado == 2U)
        {
            verde = GPIO_PIN_SET;
        }
        else if (estado.resultado == 3U ||
                 estado.resultado == 4U)
        {
            rojo = GPIO_PIN_SET;
        }
    }
    else if (estado.game_over != 0U)
    {
        if (((ahora / 500U) % 2U) == 0U)
        {
            verde = GPIO_PIN_SET;
            rojo = GPIO_PIN_SET;
        }
    }
    else
    {
        if (((ahora / 500U) % 2U) == 0U)
        {
            verde = GPIO_PIN_SET;
        }
    }

    HAL_GPIO_WritePin(
        LED_OK_GPIO_Port,
        LED_OK_Pin,
        verde);

    HAL_GPIO_WritePin(
        LED_ERROR_GPIO_Port,
        LED_ERROR_Pin,
        rojo);

    /* USER CODE END LedTimerCallback */
}

void HAL_TIM_PeriodElapsedCallback(
    TIM_HandleTypeDef *htim)
{
    /* USER CODE BEGIN Callback 0 */
    /* USER CODE END Callback 0 */

    if (htim->Instance == TIM6)
    {
        HAL_IncTick();
    }

    /* USER CODE BEGIN Callback 1 */
    /* USER CODE END Callback 1 */
}

void Error_Handler(void)
{
    /* USER CODE BEGIN Error_Handler_Debug */

    __disable_irq();

    while (1)
    {
    }

    /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT

void assert_failed(uint8_t *file, uint32_t line)
{
    /* USER CODE BEGIN 6 */
    /* USER CODE END 6 */
}

#endif /* USE_FULL_ASSERT */
