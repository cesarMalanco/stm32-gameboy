/* Pop Protocol / Suika - Game Boy STM32F429I-DISC1. */
#include "main.h"
#include "cmsis_os.h"
#include "beat_lcd.h"
#include "pop_assets.h"
#include "pop_game.h"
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
    htim3.Instance->EGR=TIM_EGR_UG;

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
static volatile GameMode gameMode=GAME_MODE_NONE;
static uint8_t selectedMode=0;
static void Beat_ExitToMenu(void)
{
    HAL_TIM_PWM_Stop(&htim3,TIM_CHANNEL_3);
    HAL_GPIO_WritePin(LED_OK_GPIO_Port,LED_OK_Pin,GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,GPIO_PIN_RESET);
    NVIC_SystemReset();
}
#define CREAM 0xFFFFF1E7UL
#define DARK  0xFF6F385BUL
#define GREEN 0xFFE78BB4UL
static void centered(int y,const char *s,uint32_t color)
{ BeatLCD_TextSmall((320-(int)strlen(s)*7)/2,y,s,color); }
static void Beat_DrawCover(void)
{
    BeatLCD_Image(pop_cover);
    centered(223,"PRESS TO START",0xFF793A60UL);
}
static void Beat_DrawInstructions(void) { BeatLCD_Image(pop_instructions); }
static void option(int y,const char *label,uint8_t selected)
{
    /* Use the artwork's buttons, add an accessible selection border. */
    uint32_t c=selected?BEAT_WHITE:0xFFA34C74UL;
    BeatLCD_FillRect(18,y,284,2,c);BeatLCD_FillRect(18,y+43,284,2,c);
    BeatLCD_FillRect(18,y,2,45,c);BeatLCD_FillRect(300,y,2,45,c);
    centered(y+17,label,BEAT_WHITE);
}
static void titleText(int y,const char *s){
    int x=(320-(int)strlen(s)*16)/2;
    BeatLCD_Text(x+1,y+1,s,BEAT_WHITE);BeatLCD_Text(x,y,s,DARK);
}
static void Beat_DrawModeSelect(void)
{
    BeatLCD_Image(pop_menu);
    titleText(22,"POP PROTOCOL");
    centered(91,"SELECCIONA UN MODO",DARK);
    option(128,"TOUCH",selectedMode==0);
    option(185,"JOYSTICK + BOTON",selectedMode==1);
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
                if (ty >= 128U && ty <= 172U)
                {
                    selectedMode = 0U;
                    confirm = 1U;
                }
                else if (ty >= 185U && ty <= 229U)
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

/* Runtime: input sampling, deterministic physics and LCD rendering have distinct owners. */
enum {UI_PLAY,UI_PAUSE,UI_RESULT,UI_MODE};
typedef struct {uint16_t x,y,sx,sy,rx,ry,rsx,rsy,jx,jy;uint8_t touch,button;uint32_t release,press;} PopInput;
typedef struct {PopGame game;uint8_t ui,choice,mode;} PopFrame;
static osMessageQueueId_t inputQueue,frameQueue;
static const osThreadAttr_t inputAttr={.name="InputTask",.stack_size=2048,.priority=osPriorityAboveNormal};
static const osThreadAttr_t gameAttr={.name="GameTask",.stack_size=4096,.priority=osPriorityNormal};
static const osThreadAttr_t renderAttr={.name="RenderTask",.stack_size=8192,.priority=osPriorityNormal};
static volatile uint8_t uiState=UI_PLAY;
static uint32_t buzzerUntil;
static uint8_t buzzing;
static void sound(uint32_t hz,uint32_t ms){
    HAL_TIM_PWM_Stop(&htim3,TIM_CHANNEL_3);
    uint32_t period=1000000U/hz;
    __HAL_TIM_SET_AUTORELOAD(&htim3,period-1U);
    __HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_3,period/2U);
    __HAL_TIM_SET_COUNTER(&htim3,0U);htim3.Instance->EGR=TIM_EGR_UG;
    buzzing=HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_3)==HAL_OK;buzzerUntil=HAL_GetTick()+ms;
}
static void updateSound(void){if(buzzing&&(int32_t)(HAL_GetTick()-buzzerUntil)>=0){HAL_TIM_PWM_Stop(&htim3,TIM_CHANNEL_3);buzzing=0;}}
static void readJoy(uint16_t *x,uint16_t *y){
    *x=*y=2048;
    if(HAL_ADC_Start(&hadc1)==HAL_OK){
        if(HAL_ADC_PollForConversion(&hadc1,10)==HAL_OK){uint16_t a=(uint16_t)HAL_ADC_GetValue(&hadc1);
            if(HAL_ADC_PollForConversion(&hadc1,10)==HAL_OK){*x=a;*y=(uint16_t)HAL_ADC_GetValue(&hadc1);}}
        HAL_ADC_Stop(&hadc1);
    }
}
static void InputTask(void *arg){
    (void)arg;PopInput in={.x=134,.y=80,.jx=2048,.jy=2048};
    uint8_t raw=0,stable=0,buttonArmed=0,touchArmed=0,clean=0,releaseCount=0;
    uint32_t since=HAL_GetTick();
    for(;;){
        if(Beat_UserExitPressed())Beat_ExitToMenu();
        uint8_t b=HAL_GPIO_ReadPin(BTN_HIT_GPIO_Port,BTN_HIT_Pin)==GPIO_PIN_RESET;
        if(b!=raw){raw=b;since=HAL_GetTick();}
        if(HAL_GetTick()-since>=25U){stable=raw;if(!stable)buttonArmed=1;else if(buttonArmed){buttonArmed=0;in.press++;}}
        in.button=stable;in.jx=in.jy=2048;
        uint8_t ui=uiState;GameMode mode=gameMode;
        if(mode==GAME_MODE_TOUCH_ONLY||ui!=UI_PLAY){
            uint8_t touched=0;uint16_t x,y;
            if(STMPE811_IsTouched(&touched)==HAL_OK){
                if(!touched){
                    if(releaseCount<2)releaseCount++;
                    if(releaseCount>=2){
                        if(in.touch){in.touch=0;in.rx=in.x;in.ry=in.y;in.rsx=in.sx;in.rsy=in.sy;in.release++;clean=0;}
                        if(!clean&&STMPE811_ClearFIFO()==HAL_OK)clean=1;
                        touchArmed=clean;
                    }
                }else{
                    releaseCount=0;
                    if(touchArmed&&Beat_ReadTouch(&x,&y)){
                        if(!in.touch){in.sx=x;in.sy=y;in.touch=1;clean=0;}
                        in.x=x;in.y=y;
                    }
                }
            }
        }else{in.touch=0;touchArmed=0;clean=0;releaseCount=0;}
        if(mode==GAME_MODE_JOYSTICK_BUTTON||ui!=UI_PLAY)readJoy(&in.jx,&in.jy);
        if(osMessageQueuePut(inputQueue,&in,0,0)!=osOK){PopInput stale;(void)osMessageQueueGet(inputQueue,&stale,NULL,0);(void)osMessageQueuePut(inputQueue,&in,0,0);}
        osDelay(8);
    }
}
static void publish(const PopFrame *f){
    if(osMessageQueuePut(frameQueue,f,0,0)!=osOK){PopFrame stale;(void)osMessageQueueGet(frameQueue,&stale,NULL,0);(void)osMessageQueuePut(frameQueue,f,0,0);}
}
static uint8_t inside(uint16_t x,uint16_t y,int l,int t,int r,int b){return x>=l&&x<=r&&y>=t&&y<=b;}
static uint8_t sameHit(const PopInput *in,int l,int t,int r,int b){return inside(in->rsx,in->rsy,l,t,r,b)&&inside(in->rx,in->ry,l,t,r,b);}
static void changeUI(PopFrame *f,uint8_t ui,uint32_t *guard,uint8_t *armed){f->ui=ui;f->choice=0;uiState=ui;*guard=HAL_GetTick()+180U;*armed=0;}
static void newGame(PopFrame *f,uint32_t *guard,uint8_t *armed){
    Pop_Init(&f->game,HAL_GetTick());changeUI(f,UI_PLAY,guard,armed);
    HAL_GPIO_WritePin(LED_OK_GPIO_Port,LED_OK_Pin,GPIO_PIN_RESET);HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,GPIO_PIN_RESET);
}
static void GameTask(void *arg){
    (void)arg;PopFrame f={0};PopInput in={.jx=2048,.jy=2048},newest;
    uint32_t prevRelease=0,prevPress=0,guard=HAL_GetTick()+180U,tick=osKernelGetTickCount();
    uint8_t armed=0,joyLatch=1,renderDiv=0;f.mode=(uint8_t)gameMode;Pop_Init(&f.game,HAL_GetTick());publish(&f);
    for(;;){
        while(osMessageQueueGet(inputQueue,&newest,NULL,0)==osOK)in=newest;
        uint8_t released=in.release!=prevRelease,pressed=in.press!=prevPress;
        prevRelease=in.release;prevPress=in.press;updateSound();
        uint32_t now=HAL_GetTick();uint8_t dirty=0;
        if(!in.touch&&!in.button&&!released&&!pressed&&(int32_t)(now-guard)>=0)armed=1;
        if(in.jy>=1600&&in.jy<=2450)joyLatch=0;
        uint8_t up=!joyLatch&&in.jy<1600,down=!joyLatch&&in.jy>2450;
        if(up||down)joyLatch=1;
        if(f.ui!=UI_PLAY){
            if(armed){
                if(up||down){uint8_t n=down?1:0;if(n!=f.choice){f.choice=n;sound(1200,65);dirty=1;}}
                uint8_t confirm=pressed;
                if(released){if(sameHit(&in,17,128,303,172)){f.choice=0;confirm=1;}else if(sameHit(&in,17,185,303,229)){f.choice=1;confirm=1;}}
                if(confirm){
                    if(f.ui==UI_MODE){gameMode=f.choice?GAME_MODE_JOYSTICK_BUTTON:GAME_MODE_TOUCH_ONLY;f.mode=(uint8_t)gameMode;newGame(&f,&guard,&armed);}
                    else if(f.choice==1){changeUI(&f,UI_MODE,&guard,&armed);}
                    else if(f.ui==UI_RESULT){newGame(&f,&guard,&armed);}
                    else {changeUI(&f,UI_PLAY,&guard,&armed);}
                    sound(1800,120);dirty=1;joyLatch=1;
                }
            }
        }else{
            if(armed){
                if(f.mode==GAME_MODE_TOUCH_ONLY){
                    if(in.touch&&inside(in.sx,in.sy,POP_LEFT,19,POP_RIGHT,POP_FLOOR))Pop_Aim(&f.game,in.x);
                    if(released){
                        if(sameHit(&in,91,190,136,209)){changeUI(&f,UI_PAUSE,&guard,&armed);sound(1500,80);dirty=1;}
                        else if(sameHit(&in,138,190,183,209)){changeUI(&f,UI_MODE,&guard,&armed);sound(1800,120);dirty=1;}
                        else if(inside(in.rsx,in.rsy,POP_LEFT,19,POP_RIGHT,POP_FLOOR)&&inside(in.rx,in.ry,POP_LEFT,19,POP_RIGHT,POP_FLOOR)){
                            Pop_Aim(&f.game,in.rx);if(Pop_Drop(&f.game))sound(1050,45);else sound(430,45);dirty=1;
                        }
                    }
                }else{
                    if(in.jx<1600)Pop_Aim(&f.game,f.game.aim-2.0f);
                    else if(in.jx>2450)Pop_Aim(&f.game,f.game.aim+2.0f);
                    if(up){changeUI(&f,UI_PAUSE,&guard,&armed);sound(1500,80);dirty=1;}
                    else if(pressed){if(Pop_Drop(&f.game))sound(1050,45);else sound(430,45);dirty=1;}
                }
            }
            if(f.ui==UI_PLAY){
                uint8_t event=Pop_Step(&f.game);
                if(event&POP_EVENT_MERGE){sound(1900,90);dirty=1;}
                if(event&POP_EVENT_OVER){changeUI(&f,UI_RESULT,&guard,&armed);sound(350,450);HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,GPIO_PIN_SET);dirty=1;}
            }
        }
        if(++renderDiv>=3||dirty){renderDiv=0;publish(&f);}
        tick+=10U;if((int32_t)(tick-osKernelGetTickCount())<=0)tick=osKernelGetTickCount()+1U;osDelayUntil(tick);
    }
}
/* Dirty tiles compose background and all overlapping sprites before writing LCD. */
#define TILE 8
#define TX 27
#define TY 20
#define BX 24
#define BY 16
static uint8_t dirtyTile[TY][TX];
static uint16_t tilePixels[TILE*TILE];
static uint32_t color565(uint16_t p){uint32_t r=(p>>11)&31U,g=(p>>5)&63U,b=p&31U;return 0xFF000000UL|(((r<<3)|(r>>2))<<16)|(((g<<2)|(g>>4))<<8)|((b<<3)|(b>>2));}
static int roundPixel(float x){return (int)(x+.5f);}
static void mark(int x,int y,int r){
    int x0=x-r-BX,y0=y-r-BY,x1=x+r-BX,y1=y+r-BY;
    if(x1<0||y1<0||x0>=TX*TILE||y0>=TY*TILE)return;
    if(x0<0)x0=0;if(y0<0)y0=0;if(x1>=TX*TILE)x1=TX*TILE-1;if(y1>=TY*TILE)y1=TY*TILE-1;
    for(int j=y0/TILE;j<=y1/TILE;j++)for(int i=x0/TILE;i<=x1/TILE;i++)dirtyTile[j][i]=1;
}
static void composeSprite(int tx,int ty,int cx,int cy,uint8_t level){
    const PopSprite *s=&pop_sprites[level];int left=cx-s->size/2,top=cy-s->size/2;
    if(left>=tx+TILE||top>=ty+TILE||left+s->size<=tx||top+s->size<=ty)return;
    for(int y=0;y<TILE;y++)for(int x=0;x<TILE;x++){
        int sx=tx+x-left,sy=ty+y-top;
        if(sx>=0&&sy>=0&&sx<s->size&&sy<s->size){int i=sy*s->size+sx;if(s->mask[i])tilePixels[y*TILE+x]=s->pixels[i];}
    }
}
static void paintBoard(const PopGame *g,const PopGame *old,uint8_t full){
    memset(dirtyTile,full?1:0,sizeof(dirtyTile));
    if(!full){
        for(unsigned i=0;i<old->count;i++){
            const PopPiece *p=&old->p[i];unsigned j=0;for(;j<g->count;j++)if(g->p[j].id==p->id)break;
            if(j==g->count||j!=i||roundPixel(p->x)!=roundPixel(g->p[j].x)||roundPixel(p->y)!=roundPixel(g->p[j].y))mark(roundPixel(p->x),roundPixel(p->y),pop_radius[p->level]+1);
        }
        for(unsigned i=0;i<g->count;i++){
            const PopPiece *p=&g->p[i];unsigned j=0;for(;j<old->count;j++)if(old->p[j].id==p->id)break;
            if(j==old->count||j!=i||roundPixel(p->x)!=roundPixel(old->p[j].x)||roundPixel(p->y)!=roundPixel(old->p[j].y))mark(roundPixel(p->x),roundPixel(p->y),pop_radius[p->level]+1);
        }
        if(roundPixel(g->aim)!=roundPixel(old->aim)||g->current!=old->current||(!g->cooldown)!=(!old->cooldown)){
            mark(roundPixel(old->aim),POP_SPAWN_Y,16);mark(roundPixel(g->aim),POP_SPAWN_Y,16);
        }
        if((g->danger!=0)!=(old->danger!=0))for(int x=0;x<TX;x++)dirtyTile[(POP_LINE-BY)/TILE][x]=1;
    }
    for(int j=0;j<TY;j++)for(int i=0;i<TX;i++)if(dirtyTile[j][i]){
        int tx=BX+i*TILE,ty=BY+j*TILE;
        for(int y=0;y<TILE;y++)for(int x=0;x<TILE;x++){
            int xx=tx+x,yy=ty+y;uint16_t v=pop_field[yy*320+xx];
            /* The background already contains the limit and machine floor.
               Flash only the pink dash pixels during a height warning. */
            if(g->danger && yy==POP_LINE &&
               ((xx>=POP_LEFT && xx<110)||(xx>=155 && xx<175)||(xx>=201 && xx<POP_RIGHT))){
                unsigned r=(v>>11)&31U, gg=(v>>5)&63U, b=v&31U;
                if(r>=23U && gg<39U && b>=12U && r*2U>gg+9U)v=0xF800;
            }
            tilePixels[y*TILE+x]=v;
        }
        for(unsigned p=0;p<g->count;p++)composeSprite(tx,ty,roundPixel(g->p[p].x),roundPixel(g->p[p].y),g->p[p].level);
        if(!g->cooldown)composeSprite(tx,ty,roundPixel(g->aim),POP_SPAWN_Y,g->current);
        for(int y=0;y<TILE;y++)for(int x=0;x<TILE;x++)BeatLCD_Pixel(tx+x,ty+y,color565(tilePixels[y*TILE+x]));
    }
}
static void restore(int x,int y,int w,int h){for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)BeatLCD_Pixel(i,j,color565(pop_field[j*320+i]));}
static void drawSprite(int cx,int cy,uint8_t level){const PopSprite *s=&pop_sprites[level];for(int y=0;y<s->size;y++)for(int x=0;x<s->size;x++)if(s->mask[y*s->size+x])BeatLCD_Pixel(cx-s->size/2+x,cy-s->size/2+y,color565(s->pixels[y*s->size+x]));}
static void hud(const PopFrame *f,const PopFrame *old,uint8_t full){
    if(full||f->game.score!=old->game.score){char text[16];snprintf(text,sizeof(text),"%lu",(unsigned long)f->game.score);restore(253,36,58,13);BeatLCD_TextSmall(282-(int)strlen(text)*7/2,37,text,BEAT_WHITE);}
    if(full||f->game.next!=old->game.next){restore(263,63,39,22);drawSprite(282,74,f->game.next);}

}
static void drawOverlay(const PopFrame *f){
    if(f->ui==UI_MODE){selectedMode=f->choice;Beat_DrawModeSelect();return;}
    BeatLCD_Image(pop_menu);
    titleText(24,f->ui==UI_RESULT?"GAME OVER":"PAUSA");
    char s[32];snprintf(s,sizeof(s),"SCORE: %lu",(unsigned long)f->game.score);centered(86,s,DARK);
    option(128,f->ui==UI_RESULT?"RESTART":"CONTINUAR",f->choice==0);option(185,"EXIT",f->choice==1);
}
static void RenderTask(void *arg){
    (void)arg;PopFrame f,old={0};uint8_t first=1;
    for(;;){
        if(osMessageQueueGet(frameQueue,&f,NULL,osWaitForever)!=osOK)continue;
        PopFrame newer;while(osMessageQueueGet(frameQueue,&newer,NULL,0)==osOK)f=newer;
        if(f.ui!=UI_PLAY){if(first||f.ui!=old.ui||f.choice!=old.choice)drawOverlay(&f);}
        else{
            uint8_t full=first||old.ui!=UI_PLAY;
            if(full)BeatLCD_Image(pop_field);
            paintBoard(&f.game,&old.game,full);hud(&f,&old,full);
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
    inputQueue=osMessageQueueNew(8,sizeof(PopInput),NULL);frameQueue=osMessageQueueNew(2,sizeof(PopFrame),NULL);
    if(!inputQueue||!frameQueue)Error_Handler();
    if(!osThreadNew(InputTask,NULL,&inputAttr)||!osThreadNew(GameTask,NULL,&gameAttr)||!osThreadNew(RenderTask,NULL,&renderAttr))Error_Handler();
    if(osKernelStart()!=osOK)Error_Handler();while(1){}
}
