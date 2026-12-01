/* Data Worm / Snake - Game Boy STM32F429I-DISC1. */
#include "main.h"
#include "cmsis_os.h"
#include "beat_lcd.h"
#include "worm_assets.h"
#include "worm_game.h"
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
    htim3.Instance->EGR = TIM_EGR_UG;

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
#define CREAM 0xFFADFF35UL
#define DARK  0xFF0A1705UL
#define GREEN 0xFF477E24UL
static void centered(int y,const char *s,uint32_t color)
{ BeatLCD_TextSmall((320-(int)strlen(s)*7)/2,y,s,color); }
static void Beat_DrawCover(void)
{
    BeatLCD_Image(worm_cover);
    centered(220,"PRESS TO START",BEAT_WHITE);
}
static void Beat_DrawInstructions(void) { BeatLCD_Image(worm_instructions); }
static void option(int y,const char *label,uint8_t selected)
{
    BeatLCD_FillRect(17,y,286,42,selected?BEAT_WHITE:GREEN);
    BeatLCD_FillRect(19,y+2,282,38,DARK);
    centered(y+16,label,selected?CREAM:BEAT_WHITE);
}
static void Beat_DrawModeSelect(void)
{
    BeatLCD_Image(worm_field);
    BeatLCD_Text(88,26,"DATA WORM",CREAM);
    centered(83,"SELECCIONA UN MODO",CREAM);
    option(124,"TOUCH",selectedMode==0);
    option(172,"JOYSTICK + BOTON",selectedMode==1);
}

static void Beat_RunMenu(void)
{
    uint8_t screen = 0U;
    uint8_t touchArmed = 0U;
    uint8_t touchClean = 0U;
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
                if (!touchClean && STMPE811_ClearFIFO()==HAL_OK) touchClean=1U;
                touchArmed = touchClean;
            }
            else if (touchArmed &&
                     Beat_ReadTouch(&tx, &ty))
            {
                touchPressed = 1U;
                touchArmed = 0U;
                touchClean = 0U;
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

/* Input events are discrete; GameTask owns all rules and sound; RenderTask owns LCD. */
typedef enum {INPUT_TOUCH=1,INPUT_DIR,INPUT_BUTTON} InputKind;
typedef struct {uint8_t kind,dir;uint16_t x,y;} WormInput;
typedef struct {WormGame game;uint8_t choice;} WormFrame;
static osMessageQueueId_t inputQueue,frameQueue;
static const osThreadAttr_t inputAttr={.name="InputTask",.stack_size=1024,.priority=osPriorityAboveNormal};
static const osThreadAttr_t gameAttr={.name="GameTask",.stack_size=4096,.priority=osPriorityNormal};
static const osThreadAttr_t renderAttr={.name="RenderTask",.stack_size=6144,.priority=osPriorityNormal};
static volatile uint8_t resultActive=0;
static uint32_t buzzerUntil;
static uint8_t buzzing;
#define CELL 12
#define BOARD_X 16
#define BOARD_Y 30
#define BODY_COLOR 0xFF55B92DUL
#define HEAD_COLOR 0xFFAAFF40UL
#define OUTLINE 0xFF244C13UL

static void sound(uint32_t hz,uint32_t ms){
    HAL_TIM_PWM_Stop(&htim3,TIM_CHANNEL_3);
    uint32_t period=1000000U/hz;
    __HAL_TIM_SET_AUTORELOAD(&htim3,period-1U);
    __HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_3,period/2U);
    __HAL_TIM_SET_COUNTER(&htim3,0U);
    htim3.Instance->EGR=TIM_EGR_UG;
    buzzing=(HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_3)==HAL_OK);
    buzzerUntil=HAL_GetTick()+ms;
}
static void updateSound(void){
    if(buzzing&&(int32_t)(HAL_GetTick()-buzzerUntil)>=0){HAL_TIM_PWM_Stop(&htim3,TIM_CHANNEL_3);buzzing=0;}
}
static int abs_int(int v){return v<0?-v:v;}
static uint8_t readJoy(uint16_t *x,uint16_t *y){
    uint8_t ok=0;
    if(HAL_ADC_Start(&hadc1)==HAL_OK){
        if(HAL_ADC_PollForConversion(&hadc1,10)==HAL_OK){
            *x=(uint16_t)HAL_ADC_GetValue(&hadc1);
            if(HAL_ADC_PollForConversion(&hadc1,10)==HAL_OK){*y=(uint16_t)HAL_ADC_GetValue(&hadc1);ok=1;}
        }
        HAL_ADC_Stop(&hadc1);
    }
    return ok;
}
static void emit(WormInput e){(void)osMessageQueuePut(inputQueue,&e,0,0);}
static void InputTask(void *arg){
    (void)arg;
    uint8_t raw=0,stable=0,buttonArmed=0,touchArmed=0,touchClean=0,joyArmed=0;
    int lastDir=-1;
    uint32_t since=HAL_GetTick();
    for(;;){
        if(Beat_UserExitPressed())Beat_ExitToMenu();
        uint8_t b=(HAL_GPIO_ReadPin(BTN_HIT_GPIO_Port,BTN_HIT_Pin)==GPIO_PIN_RESET);
        if(b!=raw){raw=b;since=HAL_GetTick();}
        if(HAL_GetTick()-since>=25U){
            stable=raw;
            if(!stable)buttonArmed=1;
            else if(buttonArmed){buttonArmed=0;if(gameMode==GAME_MODE_JOYSTICK_BUTTON||resultActive)emit((WormInput){.kind=INPUT_BUTTON});}
        }
        if(gameMode==GAME_MODE_TOUCH_ONLY||resultActive){
            uint8_t touched=0;uint16_t x,y;
            if(STMPE811_IsTouched(&touched)==HAL_OK){
                if(!touched){
                    if(!touchClean&&STMPE811_ClearFIFO()==HAL_OK)touchClean=1;
                    touchArmed=touchClean;
                }else if(touchArmed&&Beat_ReadTouch(&x,&y)){
                    touchArmed=0;touchClean=0;
                    emit((WormInput){.kind=INPUT_TOUCH,.x=x,.y=y});
                }
            }
        }else{touchArmed=0;touchClean=0;}
        if(gameMode==GAME_MODE_JOYSTICK_BUTTON||resultActive){
            uint16_t x=2048,y=2048;
            if(readJoy(&x,&y)){
                int dx=(int)x-2048,dy=(int)y-2048;
                int dir=-1;
                if(x<1600||x>2450||y<1600||y>2450){
                    if(abs_int(dx)>abs_int(dy))dir=dx<0?WORM_LEFT:WORM_RIGHT;
                    else dir=dy<0?WORM_UP:WORM_DOWN;
                }
                if(dir<0){joyArmed=1;lastDir=-1;}
                else if(joyArmed&&dir!=lastDir){lastDir=dir;emit((WormInput){.kind=INPUT_DIR,.dir=(uint8_t)dir});}
            }
        }else{joyArmed=0;lastDir=-1;}
        osDelay(8);
    }
}
static void publish(const WormFrame *f){
    if(osMessageQueuePut(frameQueue,f,0,0)!=osOK){WormFrame discarded;osMessageQueueGet(frameQueue,&discarded,NULL,0);(void)osMessageQueuePut(frameQueue,f,0,0);}
}
static int directionFromTouch(const WormGame *g,uint16_t x,uint16_t y){
    int hx=BOARD_X+(g->body[0]%WORM_COLS)*CELL+CELL/2;
    int hy=BOARD_Y+(g->body[0]/WORM_COLS)*CELL+CELL/2;
    int dx=(int)x-hx,dy=(int)y-hy;
    if(abs_int(dx)<5&&abs_int(dy)<5)return -1;
    if(abs_int(dx)>abs_int(dy))return dx<0?WORM_LEFT:WORM_RIGHT;
    return dy<0?WORM_UP:WORM_DOWN;
}
static void GameTask(void *arg){
    (void)arg;WormFrame f={0};WormInput e;
    uint32_t deadline=0,resultSince=0;
    Worm_Init(&f.game,HAL_GetTick());publish(&f);
    for(;;){
        updateSound();uint8_t changed=0;
        uint32_t now=HAL_GetTick();
        while(osMessageQueueGet(inputQueue,&e,NULL,0)==osOK){
            if(f.game.phase==WORM_OVER||f.game.phase==WORM_WON){
                if(now-resultSince<250U)continue;
                uint8_t confirm=0;
                if(e.kind==INPUT_DIR&&(e.dir==WORM_UP||e.dir==WORM_DOWN)){
                    uint8_t next=e.dir==WORM_UP?0:1;
                    if(next!=f.choice){f.choice=next;changed=1;sound(1200,65);}
                }else if(e.kind==INPUT_BUTTON)confirm=1;
                else if(e.kind==INPUT_TOUCH&&e.x>=17&&e.x<=303){
                    if(e.y>=132&&e.y<=174){f.choice=0;confirm=1;}
                    else if(e.y>=180&&e.y<=222){f.choice=1;confirm=1;}
                }
                if(confirm){
                    if(f.choice)Beat_ExitToMenu();
                    Worm_Init(&f.game,now);resultActive=0;f.choice=0;changed=1;
                    HAL_GPIO_WritePin(LED_OK_GPIO_Port,LED_OK_Pin,GPIO_PIN_RESET);
                    HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,GPIO_PIN_RESET);
                    sound(1800,120);
                    /* Discard old events, the next round needs a fresh gesture. */
                    while(osMessageQueueGet(inputQueue,&e,NULL,0)==osOK){}
                    break;
                }
                continue;
            }
            if(e.kind==INPUT_BUTTON&&gameMode==GAME_MODE_JOYSTICK_BUTTON){
                if(f.game.phase==WORM_READY||f.game.phase==WORM_PAUSED){f.game.phase=WORM_PLAY;deadline=now+Worm_Interval(&f.game);sound(1500,80);changed=1;}
                else if(f.game.phase==WORM_PLAY){f.game.phase=WORM_PAUSED;sound(1200,65);changed=1;}
                continue;
            }
            int d=-1;
            if(e.kind==INPUT_DIR&&gameMode==GAME_MODE_JOYSTICK_BUTTON)d=e.dir;
            if(e.kind==INPUT_TOUCH&&gameMode==GAME_MODE_TOUCH_ONLY)d=directionFromTouch(&f.game,e.x,e.y);
            if(d>=0&&(f.game.phase==WORM_READY||f.game.phase==WORM_PLAY)){
                if(Worm_Turn(&f.game,(WormDir)d)&&f.game.phase==WORM_READY){f.game.phase=WORM_PLAY;deadline=now+Worm_Interval(&f.game);sound(1500,80);changed=1;}
            }
        }
        if(f.game.phase==WORM_PLAY&&(int32_t)(now-deadline)>=0){
            WormEvent event=Worm_Step(&f.game);deadline=now+Worm_Interval(&f.game);changed=1;
            if(event==WORM_ATE){sound(1900,90);}
            else if(event==WORM_CRASH||event==WORM_FILLED){
                sound(event==WORM_FILLED?2200:350,450);resultActive=1;resultSince=now;f.choice=0;
                HAL_GPIO_WritePin(LED_OK_GPIO_Port,LED_OK_Pin,event==WORM_FILLED?GPIO_PIN_SET:GPIO_PIN_RESET);
                HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,event==WORM_CRASH?GPIO_PIN_SET:GPIO_PIN_RESET);
            }
        }
        if(changed)publish(&f);
        osDelay(10);
    }
}
static uint32_t color565(uint16_t p){
    uint32_t r=(p>>11)&31u,g=(p>>5)&63u,b=p&31u;
    return 0xFF000000u|(((r<<3)|(r>>2))<<16)|(((g<<2)|(g>>4))<<8)|((b<<3)|(b>>2));
}
/* One final composition per changed cell; no full redraw while moving. */
static void occupancy(const WormGame *g,uint8_t *map){
    memset(map,0,WORM_CAPACITY);
    if(g->food<WORM_CAPACITY)map[g->food]=3;
    for(uint16_t i=1;i<g->length;i++)map[g->body[i]]=1;
    map[g->body[0]]=2;
}
static void paintCell(uint16_t id,uint8_t kind,uint8_t dir){
    int x=BOARD_X+(id%WORM_COLS)*CELL,y=BOARD_Y+(id/WORM_COLS)*CELL;
    for(int i=0;i<CELL;i++)for(int j=0;j<CELL;j++){
        uint32_t c=color565(worm_field[(y+j)*320+x+i]);
        if((kind==1||kind==2)&&i>=1&&i<=10&&j>=1&&j<=10){
            c=(i==1||i==10||j==1||j==10)?OUTLINE:kind==2?HEAD_COLOR:BODY_COLOR;
            if(kind==2){
                if((dir==WORM_RIGHT&&(i==7||i==8)&&(j==3||j==8))||
                   (dir==WORM_LEFT&&(i==3||i==4)&&(j==3||j==8))||
                   (dir==WORM_UP&&(j==3||j==4)&&(i==3||i==8))||
                   (dir==WORM_DOWN&&(j==7||j==8)&&(i==3||i==8)))c=DARK;
            }
        }else if(kind==3&&worm_food_mask[j*FOOD_W+i])c=color565(worm_food[j*FOOD_W+i]);
        BeatLCD_Pixel(x+i,y+j,c);
    }
}
static void hud(const WormGame *g){
    char s[32];BeatLCD_FillRect(0,0,320,25,DARK);
    BeatLCD_TextSmall(12,7,"DATA WORM",CREAM);
    snprintf(s,sizeof(s),"SCORE: %u",(unsigned)g->score);
    BeatLCD_TextSmall(320-12-(int)strlen(s)*7,7,s,BEAT_WHITE);
}
static void footer(const WormGame *g){
    BeatLCD_FillRect(0,225,320,15,DARK);
    const char *s;
    if(g->phase==WORM_PAUSED)s="PAUSA - PULSA PARA CONTINUAR";
    else if(g->phase==WORM_READY)s=gameMode==GAME_MODE_TOUCH_ONLY?"TOCA HACIA DONDE IR":"MUEVE JOYSTICK O PULSA PE3";
    else s=gameMode==GAME_MODE_TOUCH_ONLY?"TOCA HACIA DONDE IR":"PE3: PAUSA";
    centered(227,s,CREAM);
}
static void results(const WormFrame *f){
    char s[24];BeatLCD_Image(worm_field);BeatLCD_FillRect(35,30,250,91,DARK);
    const char *title=f->game.phase==WORM_WON?"VICTORIA":"GAME OVER";
    BeatLCD_Text((320-(int)strlen(title)*16)/2,39,title,CREAM);
    snprintf(s,sizeof(s),"SCORE: %u",(unsigned)f->game.score);centered(80,s,BEAT_WHITE);
    centered(101,"RESULTADO FINAL",CREAM);
    option(132,"RESTART",f->choice==0);option(180,"EXIT",f->choice==1);
}
static void RenderTask(void *arg){
    (void)arg;WormFrame f,old={0};uint8_t first=1;
    uint8_t map[WORM_CAPACITY],oldmap[WORM_CAPACITY]={0};
    for(;;){
        if(osMessageQueueGet(frameQueue,&f,NULL,osWaitForever)!=osOK)continue;
        WormFrame newer;while(osMessageQueueGet(frameQueue,&newer,NULL,0)==osOK)f=newer;
        uint8_t ended=f.game.phase==WORM_OVER||f.game.phase==WORM_WON;
        uint8_t oldEnded=old.game.phase==WORM_OVER||old.game.phase==WORM_WON;
        if(ended){if(first||!oldEnded||f.choice!=old.choice)results(&f);}
        else{
            uint8_t full=first||oldEnded;
            if(full){BeatLCD_Image(worm_field);BeatLCD_FillRect(BOARD_X-1,BOARD_Y-1,WORM_COLS*CELL+2,1,CREAM);BeatLCD_FillRect(BOARD_X-1,BOARD_Y+WORM_ROWS*CELL,WORM_COLS*CELL+2,1,CREAM);BeatLCD_FillRect(BOARD_X-1,BOARD_Y,1,WORM_ROWS*CELL,CREAM);BeatLCD_FillRect(BOARD_X+WORM_COLS*CELL,BOARD_Y,1,WORM_ROWS*CELL,CREAM);}
            if(full||f.game.score!=old.game.score)hud(&f.game);
            if(full||f.game.phase!=old.game.phase)footer(&f.game);
            occupancy(&f.game,map);
            for(uint16_t i=0;i<WORM_CAPACITY;i++)if((full&&map[i])||(!full&&(map[i]!=oldmap[i]||(map[i]==2&&f.game.dir!=old.game.dir))))paintCell(i,map[i],f.game.dir);
            memcpy(oldmap,map,sizeof(map));
        }
        __DSB();old=f;first=0;
    }
}
int main(void){
    __enable_irq();HAL_Init();SystemClock_Config();
    MX_GPIO_Init();MX_ADC1_Init();MX_FMC_Init();MX_LTDC_Init();MX_SPI5_Init();MX_TIM3_Init();MX_I2C3_Init();
    volatile uint32_t *test=(volatile uint32_t *)0xD0050000;*test=0xA5A55A5A;if(*test!=0xA5A55A5A)Error_Handler();
    if(BeatLCD_Init(&hspi5)!=HAL_OK||STMPE811_Init()!=HAL_OK)Error_Handler();
    Beat_RunMenu();BeatLCD_Clear(BEAT_BLACK);
    if(osKernelInitialize()!=osOK)Error_Handler();
    inputQueue=osMessageQueueNew(16,sizeof(WormInput),NULL);frameQueue=osMessageQueueNew(2,sizeof(WormFrame),NULL);
    if(!inputQueue||!frameQueue)Error_Handler();
    if(!osThreadNew(InputTask,NULL,&inputAttr)||!osThreadNew(GameTask,NULL,&gameAttr)||!osThreadNew(RenderTask,NULL,&renderAttr))Error_Handler();
    if(osKernelStart()!=osOK)Error_Handler();
    while(1){}
}
