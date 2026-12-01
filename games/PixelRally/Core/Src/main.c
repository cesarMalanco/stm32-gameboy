/* Pixel Rally / 8-bit Pong - Game Boy STM32F429I-DISC1. */
#include "main.h"
#include "cmsis_os.h"
#include "beat_lcd.h"
#include "pixel_assets.h"
#include "pixel_game.h"
#include "stmpe811.h"
#include <stdio.h>
#include <string.h>
ADC_HandleTypeDef hadc1;
I2C_HandleTypeDef hi2c3;
LTDC_HandleTypeDef hltdc;
SPI_HandleTypeDef hspi5;
TIM_HandleTypeDef htim3;
SDRAM_HandleTypeDef hsdram2;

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

/* All mode-independent navigation is retained from Beat Rush. */
typedef enum {GAME_MODE_NONE=0,GAME_MODE_TOUCH_ONLY,GAME_MODE_JOYSTICK_BUTTON} GameMode;
static GameMode gameMode=GAME_MODE_NONE;
static uint8_t selectedMode=0;
static void Beat_ExitToMenu(void)
{
    HAL_TIM_PWM_Stop(&htim3,TIM_CHANNEL_3);
    HAL_GPIO_WritePin(LED_OK_GPIO_Port,LED_OK_Pin,GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,GPIO_PIN_RESET);
    NVIC_SystemReset();
}
#define CREAM 0xFFE8EAB0UL
#define DARK  0xFF092D21UL
#define GREEN 0xFF265C39UL
static void centered(int y,const char *s,uint32_t color)
{ BeatLCD_TextSmall((320-(int)strlen(s)*7)/2,y,s,color); }
static void Beat_DrawCover(void)
{
    BeatLCD_Image(pixel_cover);
    BeatLCD_FillRect(85,219,150,18,DARK);
    centered(223,"PRESS TO START",CREAM);
}
static void Beat_DrawInstructions(void) { BeatLCD_Image(pixel_instructions); }
static void option(int y,const char *label,uint8_t selected)
{
    BeatLCD_FillRect(17,y,286,42,selected?CREAM:GREEN);
    BeatLCD_FillRect(19,y+2,282,38,DARK);
    centered(y+16,label,selected?CREAM:BEAT_WHITE);
}
static void Beat_DrawModeSelect(void)
{
    BeatLCD_Image(pixel_field);
    BeatLCD_FillRect(24,40,272,64,DARK);
    BeatLCD_Text(72,48,"PIXEL RALLY",CREAM);
    centered(83,"SELECCIONA UN MODO",CREAM);
    option(124,"TOUCH",selectedMode==0);
    option(172,"JOYSTICK + BOTON",selectedMode==1);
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

/* Runtime: InputTask samples, GameTask owns the model and buzzer,
   RenderTask owns the LCD. Only copies of state cross the queues. */
typedef struct {uint16_t x,y,joy;uint8_t touch,button;uint32_t touchSerial;} PixelInput;
typedef struct {PixelGame game;uint8_t resultChoice;} PixelFrame;
static osMessageQueueId_t inputQueue,frameQueue;
static const osThreadAttr_t inputAttr={.name="InputTask",.stack_size=1024,.priority=osPriorityAboveNormal};
static const osThreadAttr_t gameAttr={.name="GameTask",.stack_size=2048,.priority=osPriorityNormal};
static const osThreadAttr_t renderAttr={.name="RenderTask",.stack_size=4096,.priority=osPriorityNormal};
static volatile uint8_t resultActive=0;
static uint32_t buzzerUntil=0;
static uint8_t buzzing=0;
static void sound(uint32_t hz,uint32_t ms){
    HAL_TIM_PWM_Stop(&htim3,TIM_CHANNEL_3);
    uint32_t period=1000000U/hz;
    __HAL_TIM_SET_AUTORELOAD(&htim3,period-1U);
    __HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_3,period/2U);
    __HAL_TIM_SET_COUNTER(&htim3,0U);
    /* transfer buffered CCR immediately */
    htim3.Instance->EGR=TIM_EGR_UG;
    buzzing=(HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_3)==HAL_OK);
    buzzerUntil=HAL_GetTick()+ms;
}
static void updateSound(void){if(buzzing && (int32_t)(HAL_GetTick()-buzzerUntil)>=0){HAL_TIM_PWM_Stop(&htim3,TIM_CHANNEL_3);buzzing=0;}}
static uint16_t readJoy(void){
    uint16_t val=2048U;
    if(HAL_ADC_Start(&hadc1)==HAL_OK){
        if(HAL_ADC_PollForConversion(&hadc1,10)==HAL_OK){
            (void)HAL_ADC_GetValue(&hadc1);
            if(HAL_ADC_PollForConversion(&hadc1,10)==HAL_OK)val=(uint16_t)HAL_ADC_GetValue(&hadc1);
        }
        HAL_ADC_Stop(&hadc1);
    }
    return val;
}
static void InputTask(void *arg){
    (void)arg;PixelInput in={.x=160,.y=132,.joy=2048};
    uint8_t raw=0,stable=0;uint32_t since=HAL_GetTick();
    uint8_t touchFifoClean=0;
    for(;;){
        if(Beat_UserExitPressed())Beat_ExitToMenu();
        uint8_t b=(HAL_GPIO_ReadPin(BTN_HIT_GPIO_Port,BTN_HIT_Pin)==GPIO_PIN_RESET);
        if(b!=raw){raw=b;since=HAL_GetTick();}
        if(HAL_GetTick()-since>=25U)stable=raw;
        in.button=stable;
        in.joy=2048;
        if(gameMode==GAME_MODE_TOUCH_ONLY || resultActive){
            uint8_t touched=0;uint16_t x,y;
            if(STMPE811_IsTouched(&touched)==HAL_OK){
                if(!touched){
                    in.touch=0;
                    /* Flush samples from the previous gesture once, not on every poll. */
                    if(gameMode==GAME_MODE_TOUCH_ONLY && !resultActive &&
                       !touchFifoClean && STMPE811_ClearFIFO()==HAL_OK)touchFifoClean=1;
                }else{
                    touchFifoClean=0;
                    if(Beat_ReadTouch(&x,&y)){
                        if(!in.touch)in.touchSerial++;
                        in.touch=1;in.x=x;in.y=y;
                    }
                }
                /* Retain the last valid position while the FIFO refills. */
            }
        }else {in.touch=0;touchFifoClean=0;}
        if(gameMode==GAME_MODE_JOYSTICK_BUTTON || resultActive)in.joy=readJoy();
        if(osMessageQueuePut(inputQueue,&in,0,0)!=osOK){PixelInput stale;osMessageQueueGet(inputQueue,&stale,NULL,0);osMessageQueuePut(inputQueue,&in,0,0);}
        osDelay(10);
    }
}
static void publish(const PixelFrame *frame){
    if(osMessageQueuePut(frameQueue,frame,0,0)!=osOK){PixelFrame stale;osMessageQueueGet(frameQueue,&stale,NULL,0);osMessageQueuePut(frameQueue,frame,0,0);}
}
static void GameTask(void *arg){
    (void)arg;PixelFrame f={0};PixelInput in={.y=132,.joy=2048},newest;
    PixelGame_Init(&f.game,HAL_GetTick());
    uint8_t prevTouch=0,prevButton=0,armed=0,joyLatch=1;
    uint32_t prevTouchSerial=0;
    uint32_t tick=osKernelGetTickCount();
    for(;;){
        while(osMessageQueueGet(inputQueue,&newest,NULL,0)==osOK)in=newest;
        /* Preserve a short valid tap even if a release is sampled before this tick. */
        uint8_t touchEdge=(in.touchSerial!=prevTouchSerial);
        uint8_t resultTouchEdge=in.touch&&!prevTouch;
        uint8_t buttonEdge=in.button&&!prevButton;
        prevTouchSerial=in.touchSerial;prevTouch=in.touch;prevButton=in.button;
        updateSound();
        if(f.game.phase==PIXEL_RESULT){
            if(!in.touch&&!in.button)armed=1;
            if(in.joy>=1600&&in.joy<=2450)joyLatch=0;
            else if(!joyLatch){uint8_t next=in.joy<1600?0:1;joyLatch=1;if(next!=f.resultChoice){f.resultChoice=next;sound(1200,65);}}
            uint8_t confirm=armed&&buttonEdge;
            if(armed&&resultTouchEdge&&in.x>=17&&in.x<=303){
                if(in.y>=132&&in.y<=173){f.resultChoice=0;confirm=1;}
                else if(in.y>=180&&in.y<=221){f.resultChoice=1;confirm=1;}
            }
            if(confirm){
                if(f.resultChoice==1){Beat_ExitToMenu();}
                PixelGame_Init(&f.game,HAL_GetTick());resultActive=0;armed=0;
                HAL_GPIO_WritePin(LED_OK_GPIO_Port,LED_OK_Pin,GPIO_PIN_RESET);
                HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,GPIO_PIN_RESET);
                sound(1800,120);
            }
        }else{
            int32_t target=f.game.player;
            if(gameMode==GAME_MODE_TOUCH_ONLY&&(in.touch||touchEdge))target=(int32_t)in.y*PIXEL_Q;
            if(gameMode==GAME_MODE_JOYSTICK_BUTTON){
                if(in.joy<1600)target-=5*PIXEL_Q;
                else if(in.joy>2450)target+=5*PIXEL_Q;
            }
            PixelGame_MovePlayer(&f.game,target,(gameMode==GAME_MODE_TOUCH_ONLY?320:5)*PIXEL_Q);
            if(f.game.phase==PIXEL_SERVE){
                uint8_t neutral=gameMode==GAME_MODE_TOUCH_ONLY?!in.touch:!in.button;
                if(neutral)armed=1;
                if((gameMode==GAME_MODE_TOUCH_ONLY&&touchEdge)||(gameMode==GAME_MODE_JOYSTICK_BUTTON&&armed&&buttonEdge)){PixelGame_Serve(&f.game);armed=0;sound(1500,80);}
            }else{
                PixelEvent event=PixelGame_Step(&f.game);
                switch(event){
                    case PIXEL_BOUNCE:sound(950,35);break;
                    case PIXEL_GOAL:sound(2000,180);armed=0;break;
                    case PIXEL_LOST_GOAL:sound(450,180);armed=0;break;
                    case PIXEL_WIN:case PIXEL_LOSS:
                        sound(event==PIXEL_WIN?2200:350,450);resultActive=1;armed=0;joyLatch=1;f.resultChoice=0;
                        HAL_GPIO_WritePin(LED_OK_GPIO_Port,LED_OK_Pin,event==PIXEL_WIN?GPIO_PIN_SET:GPIO_PIN_RESET);
                        HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,event==PIXEL_LOSS?GPIO_PIN_SET:GPIO_PIN_RESET);break;
                    default:break;
                }
            }
        }
        publish(&f);
        tick+=20U;
        if((int32_t)(tick-osKernelGetTickCount())<=0)tick=osKernelGetTickCount()+1U;
        osDelayUntil(tick);
    }
}
static uint32_t color565(uint16_t p){
    uint32_t r=(p>>11)&31u,g=(p>>5)&63u,b=p&31u;
    return 0xFF000000u|(((r<<3)|(r>>2))<<16)|(((g<<2)|(g>>4))<<8)|((b<<3)|(b>>2));
}
/* Compose the FINAL pixel before writing it to the original framebuffer.
   Layer order: field, red glove, blue glove, ball. No erase/draw phase. */
typedef struct {int player,cpu,bx,by;} SpritePositions;
static SpritePositions spritePositions(const PixelGame *g){
    return (SpritePositions){g->player/PIXEL_Q,g->cpu/PIXEL_Q,g->bx/PIXEL_Q,g->by/PIXEL_Q};
}
static uint32_t scenePixel(const SpritePositions *p,int x,int y){
    int dx=x-p->bx,dy=y-p->by;
    if(dx>=-5&&dx<=5&&dy>=-5&&dy<=5){
        int d=dx*dx+dy*dy;
        if(d<=25)return (d>=18||(dx>=-1&&dx<=1&&dy>=-1&&dy<=1))?DARK:CREAM;
    }
    int sx=x-(PIXEL_LEFT-GLOVE_W/2),sy=y-(p->player-GLOVE_H/2);
    if(sx>=0&&sx<GLOVE_W&&sy>=0&&sy<GLOVE_H){
        int k=sy*GLOVE_W+sx;if(pixel_red_mask[k])return color565(pixel_red[k]);
    }
    sx=x-(PIXEL_RIGHT-GLOVE_W/2);sy=y-(p->cpu-GLOVE_H/2);
    if(sx>=0&&sx<GLOVE_W&&sy>=0&&sy<GLOVE_H){
        int k=sy*GLOVE_W+sx;if(pixel_blue_mask[k])return color565(pixel_blue[k]);
    }
    return color565(pixel_field[y*320+x]);
}
static void paintRect(const SpritePositions *p,const SpritePositions *old,int x,int y,int w,int h){
    int x1=x+w,y1=y+h;
    if(x<0)x=0;
    if(y<24)y=24;
    if(x1>320)x1=320;
    if(y1>240)y1=240;
    for(int i=x;i<x1;i++)for(int j=y;j<y1;j++){
        uint32_t color=scenePixel(p,i,j);
        if(!old||color!=scenePixel(old,i,j))BeatLCD_Pixel(i,j,color);
    }
}
static void paintSprites(const SpritePositions *p,const SpritePositions *old){
    int lx=PIXEL_LEFT-GLOVE_W/2,rx=PIXEL_RIGHT-GLOVE_W/2;
    if(!old||p->player!=old->player){
        if(old)paintRect(p,old,lx,old->player-GLOVE_H/2,GLOVE_W,GLOVE_H);
        paintRect(p,old,lx,p->player-GLOVE_H/2,GLOVE_W,GLOVE_H);
    }
    if(!old||p->cpu!=old->cpu){
        if(old)paintRect(p,old,rx,old->cpu-GLOVE_H/2,GLOVE_W,GLOVE_H);
        paintRect(p,old,rx,p->cpu-GLOVE_H/2,GLOVE_W,GLOVE_H);
    }
    if(!old||p->bx!=old->bx||p->by!=old->by){
        if(old)paintRect(p,old,old->bx-5,old->by-5,11,11);
        paintRect(p,old,p->bx-5,p->by-5,11,11);
    }
}
static void hud(const PixelGame *g){
    char s[24];BeatLCD_FillRect(0,0,320,24,DARK);
    BeatLCD_TextSmall(8,7,"PLAYER",0xFFFF9B8EUL);BeatLCD_TextSmall(291,7,"CPU",0xFF9AD5FFUL);
    snprintf(s,sizeof(s),"%u  :  %u",(unsigned)g->score,(unsigned)g->opponent);centered(7,s,CREAM);
}
static void results(const PixelFrame *f){
    char s[24];BeatLCD_Image(pixel_field);BeatLCD_FillRect(35,32,250,198,DARK);
    centered(45,f->game.score>=PIXEL_WIN_GOALS?"VICTORIA":"DERROTA",CREAM);
    snprintf(s,sizeof(s),"%u - %u",(unsigned)f->game.score,(unsigned)f->game.opponent);
    BeatLCD_Text((320-(int)strlen(s)*16)/2,65,s,BEAT_WHITE);
    centered(108,"RESULTADO FINAL",CREAM);
    option(132,"RESTART",f->resultChoice==0);option(180,"EXIT",f->resultChoice==1);
}
static void RenderTask(void *arg){
    (void)arg;PixelFrame f,old={0};uint8_t first=1;
    for(;;){
        if(osMessageQueueGet(frameQueue,&f,NULL,osWaitForever)!=osOK)continue;
        PixelFrame newer;while(osMessageQueueGet(frameQueue,&newer,NULL,0)==osOK)f=newer;
        if(f.game.phase==PIXEL_RESULT){if(first||old.game.phase!=PIXEL_RESULT||old.resultChoice!=f.resultChoice)results(&f);}
        else{
            uint8_t redraw=first||old.game.phase!=f.game.phase||old.game.score!=f.game.score||old.game.opponent!=f.game.opponent;
            SpritePositions now=spritePositions(&f.game),before=spritePositions(&old.game);
            if(redraw){BeatLCD_Image(pixel_field);hud(&f.game);if(f.game.phase==PIXEL_SERVE){BeatLCD_FillRect(74,70,172,20,DARK);centered(75,gameMode==GAME_MODE_TOUCH_ONLY?"TOCA PARA SACAR":"PULSA PARA SACAR",CREAM);}}
            paintSprites(&now,redraw?NULL:&before);
            __DSB();
        }
        old=f;first=0;
    }
}
int main(void){
    __enable_irq();HAL_Init();SystemClock_Config();
    MX_GPIO_Init();MX_ADC1_Init();MX_FMC_Init();MX_LTDC_Init();MX_SPI5_Init();MX_TIM3_Init();MX_I2C3_Init();
    volatile uint32_t *test=(volatile uint32_t *)0xD0050000;*test=0xA5A55A5A;if(*test!=0xA5A55A5A)Error_Handler();
    if(BeatLCD_Init(&hspi5)!=HAL_OK||STMPE811_Init()!=HAL_OK)Error_Handler();
    Beat_RunMenu();BeatLCD_Clear(BEAT_BLACK);
    if(osKernelInitialize()!=osOK)Error_Handler();
    inputQueue=osMessageQueueNew(4,sizeof(PixelInput),NULL);frameQueue=osMessageQueueNew(2,sizeof(PixelFrame),NULL);
    if(!inputQueue||!frameQueue)Error_Handler();
    if(!osThreadNew(InputTask,NULL,&inputAttr)||!osThreadNew(GameTask,NULL,&gameAttr)||!osThreadNew(RenderTask,NULL,&renderAttr))Error_Handler();
    if(osKernelStart()!=osOK)Error_Handler();
    while(1){}
}
