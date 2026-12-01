/* TicDogCat - STM32F429I-DISC1. Hardware reused from BeatRush. */
#include "main.h"
#include "cmsis_os.h"
#include "beat_lcd.h"
#include "stmpe811.h"
#include "tic_assets.h"
#include "tic_rules.h"
#include <string.h>

ADC_HandleTypeDef hadc1;
I2C_HandleTypeDef hi2c3;
LTDC_HandleTypeDef hltdc;
SPI_HandleTypeDef hspi5;
TIM_HandleTypeDef htim3;
SDRAM_HandleTypeDef hsdram2;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_FMC_Init(void);
static void MX_LTDC_Init(void);
static void MX_SPI5_Init(void);
static void MX_TIM3_Init(void);
static void MX_I2C3_Init(void);

typedef enum { GAME_MODE_NONE, GAME_MODE_TOUCH_ONLY, GAME_MODE_JOYSTICK_BUTTON } GameMode;
static GameMode gameMode=GAME_MODE_NONE;
static uint8_t selectedMode=0U;
typedef enum { INPUT_CELL, INPUT_LEFT, INPUT_RIGHT, INPUT_UP, INPUT_DOWN, INPUT_CONFIRM, INPUT_RESTART, INPUT_EXIT } InputKind;
typedef struct { InputKind kind; uint8_t cell; uint32_t round; } InputEvent;
#define TIC_FOCUS_RESTART 9U
#define TIC_FOCUS_EXIT 10U
/* Single writer per counter; aligned 32-bit accesses on Cortex-M4. */
static volatile uint32_t activeRound=0U, renderedRound=0U;
typedef struct { uint8_t board[9]; uint8_t turn, focus, result; uint16_t win_mask; uint32_t round; } GameState;
static osMessageQueueId_t InputQueueHandle, GameQueueHandle;
static const osThreadAttr_t inputAttr={.name="InputTask",.stack_size=1024,.priority=osPriorityNormal};
static const osThreadAttr_t gameAttr={.name="GameTask",.stack_size=2048,.priority=osPriorityNormal};
static const osThreadAttr_t renderAttr={.name="RenderTask",.stack_size=4096,.priority=osPriorityNormal};
static void StartInputTask(void *argument);
static void StartGameTask(void *argument);
static void StartRenderTask(void *argument);
static void Beat_RunMenu(void);
static void Beat_ExitToMenu(void)
{
    HAL_TIM_PWM_Stop(&htim3,TIM_CHANNEL_3);
    HAL_GPIO_WritePin(LED_OK_GPIO_Port,LED_OK_Pin,GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,GPIO_PIN_RESET);
    NVIC_SystemReset();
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


int main(void)
{
    __enable_irq();
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init(); MX_ADC1_Init(); MX_FMC_Init(); MX_LTDC_Init();
    MX_SPI5_Init(); MX_TIM3_Init(); MX_I2C3_Init();
    volatile uint32_t *test=(volatile uint32_t *)0xD0050000U;
    *test=0xA5A55A5AU;
    if (*test!=0xA5A55A5AU) Error_Handler();
    if (BeatLCD_Init(&hspi5)!=HAL_OK) Error_Handler();
    if (STMPE811_Init()!=HAL_OK) Error_Handler();
    Beat_RunMenu();
    if (osKernelInitialize()!=osOK) Error_Handler();
    InputQueueHandle=osMessageQueueNew(16,sizeof(InputEvent),NULL);
    GameQueueHandle=osMessageQueueNew(4,sizeof(GameState),NULL);
    if (!InputQueueHandle || !GameQueueHandle) Error_Handler();
    if (!osThreadNew(StartInputTask,NULL,&inputAttr) ||
        !osThreadNew(StartGameTask,NULL,&gameAttr) ||
        !osThreadNew(StartRenderTask,NULL,&renderAttr)) Error_Handler();
    if (osKernelStart()!=osOK) Error_Handler();
    while (1) {}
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


/* Menus: same input and feedback as the Beat Rush template. */
static void Tic_Outline(int16_t x,int16_t y,int16_t w,int16_t h,uint32_t c)
{
    BeatLCD_FillRect(x,y,w,2,c); BeatLCD_FillRect(x,y+h-2,w,2,c);
    BeatLCD_FillRect(x,y,2,h,c); BeatLCD_FillRect(x+w-2,y,2,h,c);
}
static void Tic_CenterSmall(int16_t y,const char *s,uint32_t color)
{
    BeatLCD_TextSmall((int16_t)((320-(int)strlen(s)*7)/2),y,s,color);
}
static void Beat_DrawCover(void)
{
    BeatLCD_Image(tic_cover);
    BeatLCD_TextSmall(112,224,"PRESS TO START",0xFF10152DUL);
    Tic_CenterSmall(223,"PRESS TO START",BEAT_WHITE);
}
static void Beat_DrawInstructions(void) { BeatLCD_Image(tic_instructions); }
static void Beat_DrawModeSelect(void)
{
    BeatLCD_Image(tic_modes);
    /* Transparent glyphs only: no solid background rectangles. */
    BeatLCD_Text(89,6,"TICDOGCAT",0xFF10152DUL);
    BeatLCD_Text(88,5,"TICDOGCAT",0xFFB8FF52UL);
    BeatLCD_TextSmall(98,115,"SELECCIONA UN MODO",0xFF10152DUL);
    Tic_CenterSmall(114,"SELECCIONA UN MODO",BEAT_WHITE);
    Tic_CenterSmall(140,"TOUCH",BEAT_WHITE);
    Tic_CenterSmall(188,"JOYSTICK + BOTON",BEAT_WHITE);
    Tic_Outline(18,selectedMode==0U?126:173,284,38,BEAT_WHITE);
}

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

/* Shared touch detector for menus and gameplay. Accept the first valid
   XY sample, then wait for a real release before accepting another tap. */
typedef struct {
    uint8_t armed, releaseSeen, idle;
    uint32_t releaseSince;
} TicTouch;

static uint8_t Tic_TouchPoll(TicTouch *t,uint8_t accept,
                            uint16_t *x,uint16_t *y)
{
    uint8_t touched=0U;
    t->idle=0U;
    if(STMPE811_IsTouched(&touched)!=HAL_OK) {
        t->releaseSeen=0U;
        return 0U;
    }
    uint32_t now=HAL_GetTick();
    if(!touched) {
        if(!t->releaseSeen) {
            t->releaseSeen=1U;
            t->releaseSince=now;
        }
        /* Discard old samples only while the panel is released.
           Do not reset the FIFO on a new press. */
        if(STMPE811_ClearIdleFIFO()!=HAL_OK) {
            t->releaseSeen=0U;
            t->armed=0U;
            return 0U;
        }
        if(now-t->releaseSince>=10U) {
            t->armed=1U;
            t->idle=1U;
        }
        return 0U;
    }
    t->releaseSeen=0U;
    /* A touch that began during rendering must not place a piece later. */
    if(!accept) { t->armed=0U; return 0U; }
    if(!t->armed) return 0U;
    if(!Beat_ReadTouch(x,y)) return 0U;
    t->armed=0U;
    return 1U;
}

/* ================= NAVEGACION ==================== */
static uint8_t Beat_UserExitPressed(void)
{
    static uint8_t armed = 0U, down = 0U;
    static uint32_t since = 0U;
    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET) {
        armed = 1U; down = 0U; return 0U;
    }
    if (!armed) return 0U;
    if (!down) { down=1U; since=HAL_GetTick(); }
    if (HAL_GetTick()-since >= 30U) { armed=0U; return 1U; }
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
    htim3.Instance->EGR = TIM_EGR_UG;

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
    TicTouch touch={0};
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

        /* Same touch detector as the board, including FIFO cleanup. */
        touchPressed=Tic_TouchPoll(&touch,screen!=3U,&tx,&ty);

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
                tx >= 16U && tx <= 304U)
            {
                if (ty >= 124U && ty <= 166U)
                {
                    selectedMode = 0U;
                    confirm = 1U;
                }
                else if (ty >= 171U && ty <= 214U)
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
            if (touch.idle && !buttonRaw && !buttonStable)
                return;
        }

        HAL_Delay(5U);
    }
}


/* Grid boundaries match the supplied 320x240 board art. */
static const int16_t gridX[4]={61,128,192,259};
static const int16_t gridY[4]={23,88,152,217};
static uint8_t Tic_CellAt(uint16_t x,uint16_t y)
{
    for(uint8_t r=0;r<3;r++) for(uint8_t c=0;c<3;c++)
        if(x>=gridX[c] && x<gridX[c+1] && y>=gridY[r] && y<gridY[r+1]) return r*3U+c;
    return 255U;
}
static void Tic_Send(InputKind kind,uint8_t cell,uint32_t round)
{
    InputEvent e={kind,cell,round};
    /* Events (not continuous samples) preserve input order. */
    (void)osMessageQueuePut(InputQueueHandle,&e,0,osWaitForever);
}
static uint8_t Tic_ReadJoystick(uint16_t *x,uint16_t *y)
{
    uint8_t ok=0U;
    if(HAL_ADC_Start(&hadc1)==HAL_OK) {
        if(HAL_ADC_PollForConversion(&hadc1,10U)==HAL_OK) {
            *x=(uint16_t)HAL_ADC_GetValue(&hadc1);
            if(HAL_ADC_PollForConversion(&hadc1,10U)==HAL_OK) { *y=(uint16_t)HAL_ADC_GetValue(&hadc1);ok=1U; }
        }
        HAL_ADC_Stop(&hadc1);
    }
    return ok;
}
static void StartInputTask(void *argument)
{
    (void)argument;
    TicTouch touch={0};
    uint8_t joyArmed=0U, raw=0U, stable=0U;
    uint32_t since=HAL_GetTick(), inputRound=0U;
    for(;;) {
        if(Beat_UserExitPressed()) Beat_ExitToMenu();
        uint32_t round=activeRound;
        if(round!=inputRound) {
            inputRound=round;
            joyArmed=0U;
            raw=stable=(HAL_GPIO_ReadPin(BTN_HIT_GPIO_Port,BTN_HIT_Pin)==GPIO_PIN_RESET);
            since=HAL_GetTick();
        }
        /* Keep release detection running during drawing, but do not
           accept a move until the new board is ready. */
        if(gameMode==GAME_MODE_TOUCH_ONLY) {
            uint16_t x,y;
            uint8_t ready=(round!=0U && renderedRound==round);
            if(Tic_TouchPoll(&touch,ready,&x,&y)) {
                uint8_t cell=Tic_CellAt(x,y);
                if(cell<9U) Tic_Send(INPUT_CELL,cell,round);
                else if(y>=217U && y<240U) {
                    if(x<157U) Tic_Send(INPUT_RESTART,0U,round);
                    else if(x>=163U && x<320U) Tic_Send(INPUT_EXIT,0U,round);
                }
            }
        } else {
            if(!round || renderedRound!=round) { osDelay(5U);continue; }
            uint16_t x=2048U,y=2048U;
            if(Tic_ReadJoystick(&x,&y)) {
                int32_t dx=(int32_t)x-2048, dy=(int32_t)y-2048;
                int32_t ax=dx<0?-dx:dx, ay=dy<0?-dy:dy;
                if(ax<400 && ay<400) joyArmed=1U;
                else if(joyArmed && (ax>650 || ay>650)) {
                    if(ax>=ay) Tic_Send(dx<0?INPUT_LEFT:INPUT_RIGHT,0U,round);
                    else Tic_Send(dy<0?INPUT_UP:INPUT_DOWN,0U,round);
                    joyArmed=0U;
                }
            }
            uint8_t nowRaw=HAL_GPIO_ReadPin(BTN_HIT_GPIO_Port,BTN_HIT_Pin)==GPIO_PIN_RESET;
            uint32_t now=HAL_GetTick();
            if(nowRaw!=raw) { raw=nowRaw;since=now; }
            if(raw!=stable && now-since>=25U) { stable=raw; if(stable) Tic_Send(INPUT_CONFIRM,0U,round); }
        }
        osDelay(gameMode==GAME_MODE_TOUCH_ONLY?5U:10U);
    }
}
static uint8_t toneOn=0U;
static uint32_t toneUntil=0U;
static void Tic_Tone(uint32_t hz,uint32_t ms)
{
    uint32_t period=1000000U/hz;
    HAL_TIM_PWM_Stop(&htim3,TIM_CHANNEL_3);
    __HAL_TIM_SET_AUTORELOAD(&htim3,period-1U);
    __HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_3,period/2U);
    htim3.Instance->EGR=TIM_EGR_UG;
    __HAL_TIM_SET_COUNTER(&htim3,0U);
    toneOn=(HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_3)==HAL_OK);
    toneUntil=osKernelGetTickCount()+ms;
}
static void Tic_Publish(const GameState *s)
{
    /* Keep most recent state if renderer is busy. */
    if(osMessageQueuePut(GameQueueHandle,s,0,0)!=osOK) {
        GameState discarded;
        (void)osMessageQueueGet(GameQueueHandle,&discarded,NULL,0);
        (void)osMessageQueuePut(GameQueueHandle,s,0,0);
    }
}
static void Tic_NewRound(GameState *s)
{
    uint32_t n=s->round+1U;
    memset(s,0,sizeof(*s));s->round=n;s->turn=TIC_CAT;
    activeRound=n;
    HAL_GPIO_WritePin(LED_OK_GPIO_Port,LED_OK_Pin,GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,GPIO_PIN_RESET);
}
static void StartGameTask(void *argument)
{
    (void)argument;
    GameState s={0};Tic_NewRound(&s);Tic_Publish(&s);
    for(;;) {
        if(toneOn && (int32_t)(osKernelGetTickCount()-toneUntil)>=0) {
            HAL_TIM_PWM_Stop(&htim3,TIM_CHANNEL_3);toneOn=0U;
        }
        InputEvent e;
        if(osMessageQueueGet(InputQueueHandle,&e,NULL,10U)!=osOK) continue;
        if(e.round!=s.round) continue; /* Never apply an old-round event. */
        if(e.kind==INPUT_EXIT || (e.kind==INPUT_CONFIRM && s.focus==TIC_FOCUS_EXIT)) {
            Tic_Tone(1800U,90U);osDelay(90U);Beat_ExitToMenu();
        }
        if(e.kind==INPUT_RESTART || (e.kind==INPUT_CONFIRM && s.focus==TIC_FOCUS_RESTART)) {
            Tic_NewRound(&s);Tic_Tone(1800U,100U);Tic_Publish(&s);continue;
        }
        uint8_t f=s.focus;
        if(f>=TIC_FOCUS_RESTART) {
            if(e.kind==INPUT_LEFT) f=TIC_FOCUS_RESTART;
            else if(e.kind==INPUT_RIGHT) f=TIC_FOCUS_EXIT;
            else if(e.kind==INPUT_UP && !s.result) f=(f==TIC_FOCUS_RESTART)?6U:8U;
        } else if(!s.result) {
            if(e.kind==INPUT_LEFT && f%3U>0U) f--;
            else if(e.kind==INPUT_RIGHT && f%3U<2U) f++;
            else if(e.kind==INPUT_UP && f>=3U) f-=3U;
            else if(e.kind==INPUT_DOWN) {
                if(f<6U) f+=3U;
                else f=(f==8U)?TIC_FOCUS_EXIT:TIC_FOCUS_RESTART;
            }
        }
        if(f!=s.focus) { s.focus=f;Tic_Tone(1200U,50U);Tic_Publish(&s); }
        if(s.result || (e.kind!=INPUT_CELL && e.kind!=INPUT_CONFIRM)) continue;
        uint8_t cell=e.kind==INPUT_CELL?e.cell:s.focus;
        if(cell>=9U) continue;
        if(s.board[cell]) { Tic_Tone(300U,90U);continue; }
        s.board[cell]=s.turn;
        s.result=Tic_Result(s.board,&s.win_mask);
        if(s.result && gameMode==GAME_MODE_JOYSTICK_BUTTON) s.focus=TIC_FOCUS_RESTART;
        if(s.result==TIC_DRAW) { Tic_Tone(600U,200U); }
        else if(s.result) {
            HAL_GPIO_WritePin(LED_OK_GPIO_Port,LED_OK_Pin,GPIO_PIN_SET);
            Tic_Tone(1800U,220U);
        } else { s.turn=s.turn==TIC_CAT?TIC_DOG:TIC_CAT;Tic_Tone(1500U,65U); }
        Tic_Publish(&s);
    }
}
static uint32_t Tic_RGB565(uint16_t p)
{
    uint32_t r=(p>>11)&31U,g=(p>>5)&63U,b=p&31U;
    return 0xFF000000U|(((r<<3)|(r>>2))<<16)|(((g<<2)|(g>>4))<<8)|((b<<3)|(b>>2));
}
static void Tic_Restore(int16_t x0,int16_t y0,int16_t x1,int16_t y1)
{
    for(int16_t x=x0;x<x1;x++) for(int16_t y=y0;y<y1;y++)
        BeatLCD_Pixel(x,y,Tic_RGB565(tic_board[(uint32_t)y*320U+x]));
}
static void Tic_DrawCell(const GameState *s,uint8_t i)
{
    uint8_t r=i/3U,c=i%3U;
    int16_t x0=gridX[c]+2,y0=gridY[r]+2,x1=gridX[c+1]-2,y1=gridY[r+1]-2;
    Tic_Restore(x0,y0,x1,y1);
    if(s->board[i]) {
        const uint16_t *sprite=s->board[i]==TIC_CAT?tic_cat:tic_dog;
        int16_t x=(x0+x1-54)/2,y=(y0+y1-54)/2;
        for(int16_t sx=0;sx<54;sx++) for(int16_t sy=0;sy<54;sy++) {
            uint16_t p=sprite[(uint32_t)sy*54U+sx];
            if(p!=TIC_TRANSPARENT) BeatLCD_Pixel(x+sx,y+sy,Tic_RGB565(p));
        }
    }
    if(s->win_mask & (1U<<i)) Tic_Outline(x0,y0,x1-x0,y1-y0,0xFFB8FF52UL);
    else if(!s->result && gameMode==GAME_MODE_JOYSTICK_BUTTON && s->focus==i)
        Tic_Outline(x0,y0,x1-x0,y1-y0,BEAT_WHITE);
}
static void Tic_DrawStatus(const GameState *s)
{
    BeatLCD_FillRect(65,2,190,18,0xFF0A0A26UL);
    if(s->result==TIC_CAT) Tic_CenterSmall(6,"GANA EL GATO!",0xFFB8FF52UL);
    else if(s->result==TIC_DOG) Tic_CenterSmall(6,"GANA EL PERRO!",0xFF84C5FFUL);
    else if(s->result==TIC_DRAW) Tic_CenterSmall(6,"EMPATE!",BEAT_YELLOW);
    else if(s->turn==TIC_CAT) Tic_CenterSmall(6,"TURNO: GATO",0xFFB8FF52UL);
    else Tic_CenterSmall(6,"TURNO: PERRO",0xFF84C5FFUL);
}
static void Tic_DrawActions(const GameState *s)
{
    uint32_t bg=0xFF0A0A26UL;
    uint32_t restartColor=0xFF84C5FFUL,exitColor=0xFFB8FF52UL;
    if(gameMode==GAME_MODE_JOYSTICK_BUTTON) {
        if(s->focus==TIC_FOCUS_RESTART) restartColor=BEAT_WHITE;
        if(s->focus==TIC_FOCUS_EXIT) exitColor=BEAT_WHITE;
    }
    BeatLCD_FillRect(0,219,320,21,bg);
    Tic_Outline(3,220,154,19,restartColor);
    Tic_Outline(163,220,154,19,exitColor);
    BeatLCD_TextSmall(55,225,"RESTART",restartColor);
    BeatLCD_TextSmall(226,225,"EXIT",exitColor);
}
static void StartRenderTask(void *argument)
{
    (void)argument;
    GameState current, previous={0};uint8_t first=1U;
    for(;;) {
        if(osMessageQueueGet(GameQueueHandle,&current,NULL,osWaitForever)!=osOK) continue;
        while(osMessageQueueGet(GameQueueHandle,&current,NULL,0)==osOK) {}
        uint8_t full=first || current.round!=previous.round;
        if(full) BeatLCD_Image(tic_board);
        if(full || current.turn!=previous.turn || current.result!=previous.result) Tic_DrawStatus(&current);
        if(full || (gameMode==GAME_MODE_JOYSTICK_BUTTON && current.focus!=previous.focus &&
                    (current.focus>=TIC_FOCUS_RESTART || previous.focus>=TIC_FOCUS_RESTART))) Tic_DrawActions(&current);
        for(uint8_t i=0;i<9;i++) {
            if(full || current.board[i]!=previous.board[i] ||
                ((current.win_mask^previous.win_mask)&(1U<<i)) ||
                (gameMode==GAME_MODE_JOYSTICK_BUTTON &&
                 (current.focus!=previous.focus || current.result!=previous.result) &&
                 (i==current.focus || i==previous.focus))) Tic_DrawCell(&current,i);
        }
        previous=current;first=0U;
        if(full) { __DSB(); renderedRound=current.round; }
    }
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
