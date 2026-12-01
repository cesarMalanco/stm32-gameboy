/* Bit by Bit - Game Boy STM32F429I-DISC1. */
#include "main.h"
#include "cmsis_os.h"
#include "beat_lcd.h"
#include "bit_assets.h"
#include "bit_game.h"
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
#define CREAM 0xFFFFE6B4UL
#define DARK  0xFF141923UL
#define GOLD  0xFFFFD040UL
#define INK   0xFF17191CUL
static void centered(int y,const char *s,uint32_t color)
{ BeatLCD_TextSmall((320-(int)strlen(s)*7)/2,y,s,color); }
static void largeCentered(int y,const char *s,uint32_t color)
{ BeatLCD_Text((320-(int)strlen(s)*16)/2,y,s,color); }
static void Beat_DrawCover(void){
    BeatLCD_Image(bit_cover);largeCentered(25,"BIT BY BIT",BEAT_WHITE);
    centered(207,"PRESS TO START",CREAM);
}
static void Beat_DrawInstructions(void){
    BeatLCD_Image(bit_instructions);
    centered(14,"COMO JUGAR",BEAT_WHITE);
    centered(42,"MEMORIA",GOLD);
    BeatLCD_TextSmall(123,66,"1. OBSERVA",INK);
    BeatLCD_TextSmall(123,78,"Mira y escucha",INK);
    BeatLCD_TextSmall(123,90,"la secuencia.",INK);
    BeatLCD_TextSmall(123,112,"2. REPITE",INK);
    BeatLCD_TextSmall(123,124,"Pulsa los colores",INK);
    BeatLCD_TextSmall(123,136,"en el mismo orden.",INK);
    BeatLCD_TextSmall(123,160,"3. AVANZA",INK);
    BeatLCD_TextSmall(123,172,"Cada ronda suma",INK);
    BeatLCD_TextSmall(123,184,"un paso. No falles.",INK);
}
static void outline(int x,int y,int w,int h,uint32_t color){
    BeatLCD_FillRect(x,y,w,2,color);BeatLCD_FillRect(x,y+h-2,w,2,color);
    BeatLCD_FillRect(x,y,2,h,color);BeatLCD_FillRect(x+w-2,y,2,h,color);
}
/* Existing 7x10 font; enlarge to 10x20 without introducing a new driver. */
extern const uint16_t LCD_Font7x10[];
static void modeTitle(void){
    const char *s="BIT BY BIT";
    for(int i=0;s[i];i++)for(int y=0;y<20;y++)for(int x=0;x<10;x++){
        uint16_t bits=LCD_Font7x10[((unsigned char)s[i]-32U)*10U+(unsigned)y/2U];
        if((bits<<(x*7/10))&0x8000U)BeatLCD_Pixel(110+i*10+x,7+y,BEAT_WHITE);
    }
}
static void Beat_DrawModeSelect(void){
    BeatLCD_Image(bit_modes);
    modeTitle();
    centered(137,"SELECCIONA UN MODO",BEAT_WHITE);
    centered(161,"TOUCH",BEAT_WHITE);
    centered(199,"JOYSTICK + BOTON",BEAT_WHITE);
    outline(29,selectedMode?193:154,262,27,GOLD);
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
                tx >= 26U && tx <= 294U)
            {
                if (ty >= 150U && ty <= 184U)
                {
                    selectedMode = 0U;
                    confirm = 1U;
                }
                else if (ty >= 190U && ty <= 223U)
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

/* Three tasks: input, state machine/audio, rendering. */
typedef struct {uint16_t x,y,jx,jy;uint8_t touch,button;uint32_t touchSerial,buttonSerial;} BitInput;
typedef struct {BitGame game;uint8_t focus,resultChoice,best;} BitFrame;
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

static void readJoy(uint16_t *x,uint16_t *y){
    *x=*y=2048U;
    if(HAL_ADC_Start(&hadc1)==HAL_OK){
        if(HAL_ADC_PollForConversion(&hadc1,10)==HAL_OK){
            uint16_t a=(uint16_t)HAL_ADC_GetValue(&hadc1);
            if(HAL_ADC_PollForConversion(&hadc1,10)==HAL_OK){*x=a;*y=(uint16_t)HAL_ADC_GetValue(&hadc1);}
        }
        HAL_ADC_Stop(&hadc1);
    }
}
static void InputTask(void *arg){
    (void)arg;BitInput in={.jx=2048,.jy=2048};
    uint8_t raw=0,stable=0,clean=0;uint32_t since=HAL_GetTick();
    for(;;){
        if(Beat_UserExitPressed())Beat_ExitToMenu();
        uint8_t b=(HAL_GPIO_ReadPin(BTN_HIT_GPIO_Port,BTN_HIT_Pin)==GPIO_PIN_RESET);
        if(b!=raw){raw=b;since=HAL_GetTick();}
        if(HAL_GetTick()-since>=25U && stable!=raw){stable=raw;if(stable)++in.buttonSerial;}
        in.button=stable;in.jx=in.jy=2048;
        if(gameMode==GAME_MODE_TOUCH_ONLY || resultActive){
            uint8_t touched=0;uint16_t x,y;
            if(STMPE811_IsTouched(&touched)==HAL_OK){
                if(!touched){in.touch=0;if(!clean&&STMPE811_ClearFIFO()==HAL_OK)clean=1;}
                else {clean=0;if(Beat_ReadTouch(&x,&y)){if(!in.touch){++in.touchSerial;in.x=x;in.y=y;}in.touch=1;}}
            }
        }else{in.touch=0;clean=0;}
        if(gameMode==GAME_MODE_JOYSTICK_BUTTON || resultActive)readJoy(&in.jx,&in.jy);
        if(osMessageQueuePut(inputQueue,&in,0,0)!=osOK){BitInput stale;osMessageQueueGet(inputQueue,&stale,NULL,0);osMessageQueuePut(inputQueue,&in,0,0);}
        osDelay(10);
    }
}
/* Exact rectangular regions of the nine pads in the resized cover art. */
static const uint8_t padX[3]={91,137,184},padY[3]={75,111,147};
#define PAD_W 46
#define PAD_H 36
static uint8_t hitPad(uint16_t x,uint16_t y){
    for(uint8_t r=0;r<3;r++)for(uint8_t c=0;c<3;c++)
        if(x>=padX[c]&&x<padX[c]+PAD_W&&y>=padY[r]&&y<padY[r]+PAD_H)return (uint8_t)(r*3+c);
    return BIT_NONE;
}
static uint8_t moveFocus(uint8_t focus,uint16_t x,uint16_t y,uint8_t *latch){
    int dx=(int)x-2048,dy=(int)y-2048;
    if(x>=1600&&x<=2450&&y>=1600&&y<=2450){*latch=0;return focus;}
    if(*latch)return focus;
    *latch=1;
    int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy,r=focus/3,c=focus%3;
    if(ax>=ay){if(x<1600&&c>0)--c;else if(x>2450&&c<2)++c;}
    else {if(y<1600&&r>0)--r;else if(y>2450&&r<2)++r;}
    return (uint8_t)(r*3+c);
}
static void publish(const BitFrame *f){
    if(osMessageQueuePut(frameQueue,f,0,0)!=osOK){BitFrame stale;osMessageQueueGet(frameQueue,&stale,NULL,0);osMessageQueuePut(frameQueue,f,0,0);}
}
static const uint16_t tones[9]={523,587,659,698,784,880,988,1047,1175};
static void GameTask(void *arg){
    (void)arg;BitFrame f={.focus=4};BitInput in={.jx=2048,.jy=2048},newest;
    Bit_Init(&f.game,HAL_GetTick()^DWT->CYCCNT,HAL_GetTick());
    uint32_t touchSerial=0,buttonSerial=0,tick=osKernelGetTickCount();
    uint8_t armed=0,latch=1;
    for(;;){
        while(osMessageQueueGet(inputQueue,&newest,NULL,0)==osOK)in=newest;
        uint8_t touchEdge=in.touchSerial!=touchSerial,buttonEdge=in.buttonSerial!=buttonSerial;
        touchSerial=in.touchSerial;buttonSerial=in.buttonSerial;
        uint32_t now=HAL_GetTick();updateSound();
        if(f.game.phase==BIT_OVER||f.game.phase==BIT_WIN){
            if(!in.touch&&!in.button&&!touchEdge&&!buttonEdge)armed=1;
            if(in.jy>=1600&&in.jy<=2450)latch=0;
            else if(!latch){latch=1;uint8_t next=in.jy<1600?0:1;if(next!=f.resultChoice){f.resultChoice=next;sound(1200,65);}}
            uint8_t confirm=armed&&buttonEdge;
            if(armed&&touchEdge&&in.x>=26&&in.x<=294){if(in.y>=150&&in.y<=184){f.resultChoice=0;confirm=1;}else if(in.y>=190&&in.y<=223){f.resultChoice=1;confirm=1;}}
            if(confirm){if(f.resultChoice)Beat_ExitToMenu();Bit_Init(&f.game,now^f.game.rng,now);f.focus=4;resultActive=0;armed=0;latch=1;
                HAL_GPIO_WritePin(LED_OK_GPIO_Port,LED_OK_Pin,GPIO_PIN_RESET);HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,GPIO_PIN_RESET);sound(1800,120);}
        }else{
            uint8_t key=BIT_NONE,oldPhase=f.game.phase;
            if(oldPhase==BIT_INPUT){
                if(gameMode==GAME_MODE_JOYSTICK_BUTTON){uint8_t n=moveFocus(f.focus,in.jx,in.jy,&latch);if(n!=f.focus){f.focus=n;sound(1200,45);}}
                if((gameMode==GAME_MODE_TOUCH_ONLY&&!in.touch&&!touchEdge)||(gameMode==GAME_MODE_JOYSTICK_BUTTON&&!in.button&&!buttonEdge))armed=1;
                if(armed&&gameMode==GAME_MODE_TOUCH_ONLY&&touchEdge){key=hitPad(in.x,in.y);}
                if(armed&&gameMode==GAME_MODE_JOYSTICK_BUTTON&&buttonEdge)key=f.focus;
                if(key<9)armed=0;
            }else armed=0;
            BitEvent event=Bit_Step(&f.game,now,key);
            if(f.game.completed>f.best)f.best=f.game.completed;
            if(event==BIT_NOTE)sound(tones[f.game.lit],f.game.phase==BIT_SHOW_ON?Bit_NoteMs(&f.game):150);
            else if(event==BIT_CORRECT)sound(1800,220);
            else if(event==BIT_WRONG||event==BIT_FINISHED){sound(event==BIT_WRONG?300:2200,500);resultActive=1;armed=0;latch=1;f.resultChoice=0;
                HAL_GPIO_WritePin(LED_OK_GPIO_Port,LED_OK_Pin,event==BIT_FINISHED?GPIO_PIN_SET:GPIO_PIN_RESET);HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,event==BIT_WRONG?GPIO_PIN_SET:GPIO_PIN_RESET);}
            if(oldPhase!=BIT_INPUT&&f.game.phase==BIT_INPUT)latch=1;
        }
        publish(&f);tick+=10U;if((int32_t)(tick-osKernelGetTickCount())<=0)tick=osKernelGetTickCount()+1;osDelayUntil(tick);
    }
}
static uint32_t color565(uint16_t p){uint32_t r=(p>>11)&31u,g=(p>>5)&63u,b=p&31u;return 0xff000000u|(((r<<3)|(r>>2))<<16)|(((g<<2)|(g>>4))<<8)|((b<<3)|(b>>2));}
static void drawPad(uint8_t key,uint8_t lit,uint8_t focus){
    int x0=padX[key%3],y0=padY[key/3];
    for(int y=y0;y<y0+PAD_H;y++)for(int x=x0;x<x0+PAD_W;x++){
        uint32_t c=color565(bit_cover[y*320+x]);
        if(key!=lit){uint32_t r=((c>>16)&255)*48/100,g=((c>>8)&255)*48/100,b=(c&255)*48/100;c=0xff000000u|(r<<16)|(g<<8)|b;}
        if(key==focus&&(x==x0||x==x0+PAD_W-1||y==y0||y==y0+PAD_H-1))c=BEAT_WHITE;
        BeatLCD_Pixel(x,y,c);
    }
}
static uint8_t visualFocus(const BitFrame *f){return gameMode==GAME_MODE_JOYSTICK_BUTTON&&(f->game.phase==BIT_INPUT||f->game.phase==BIT_FEEDBACK)?f->focus:BIT_NONE;}
static uint8_t phaseLabel(uint8_t phase){return phase==BIT_SHOW_ON||phase==BIT_SHOW_OFF?BIT_SHOW_ON:phase==BIT_FEEDBACK?BIT_INPUT:phase;}
static void hud(const BitFrame *f){
    char s[32];BeatLCD_FillRect(76,22,168,31,DARK);BeatLCD_FillRect(68,200,184,20,DARK);
    snprintf(s,sizeof(s),"RONDA %u  REC %u",(unsigned)f->game.length,(unsigned)f->best);centered(25,s,CREAM);
    const char *status="PREPARATE";
    if(f->game.phase==BIT_SHOW_ON||f->game.phase==BIT_SHOW_OFF)status="OBSERVA Y ESCUCHA";
    else if(f->game.phase==BIT_INPUT||f->game.phase==BIT_FEEDBACK)status="TU TURNO";
    else if(f->game.phase==BIT_ROUND_OK)status="CORRECTO";
    centered(39,status,BEAT_WHITE);
    if(f->game.phase==BIT_INPUT||f->game.phase==BIT_FEEDBACK){snprintf(s,sizeof(s),"PASO %u / %u",(unsigned)(f->game.pos<f->game.length?f->game.pos+1:f->game.length),(unsigned)f->game.length);centered(205,s,GOLD);}
    else centered(205,"BIT BY BIT",CREAM);
}
static void results(const BitFrame *f){
    char s[32];BeatLCD_Image(bit_modes);
    centered(12,f->game.phase==BIT_WIN?"VICTORIA":"GAME OVER",BEAT_WHITE);
    BeatLCD_FillRect(79,45,162,81,DARK);outline(79,45,162,81,CREAM);
    snprintf(s,sizeof(s),"RONDAS: %u",(unsigned)f->game.completed);centered(58,s,CREAM);
    snprintf(s,sizeof(s),"RECORD: %u",(unsigned)f->best);centered(77,s,GOLD);
    if(f->game.phase==BIT_OVER)centered(99,"SECUENCIA INCORRECTA",BEAT_WHITE);else centered(99,"MEMORIA COMPLETA",BEAT_WHITE);
    centered(161,"RESTART",BEAT_WHITE);centered(199,"EXIT",BEAT_WHITE);outline(29,f->resultChoice?193:154,262,27,GOLD);
}
static void RenderTask(void *arg){
    (void)arg;BitFrame f,old={0};uint8_t first=1;
    for(;;){
        if(osMessageQueueGet(frameQueue,&f,NULL,osWaitForever)!=osOK)continue;
        BitFrame newer;while(osMessageQueueGet(frameQueue,&newer,NULL,0)==osOK)f=newer;
        uint8_t result=f.game.phase==BIT_OVER||f.game.phase==BIT_WIN;
        uint8_t oldResult=old.game.phase==BIT_OVER||old.game.phase==BIT_WIN;
        if(result){if(first||!oldResult||old.resultChoice!=f.resultChoice)results(&f);}
        else {
            uint8_t redraw=first||oldResult,focus=visualFocus(&f),oldFocus=visualFocus(&old);
            if(redraw)BeatLCD_Image(bit_cover);
            if(redraw||phaseLabel(f.game.phase)!=phaseLabel(old.game.phase)||f.game.length!=old.game.length||((f.game.phase==BIT_INPUT||f.game.phase==BIT_FEEDBACK)&&f.game.pos!=old.game.pos)||f.best!=old.best)hud(&f);
            for(uint8_t i=0;i<9;i++)if(redraw||(i==f.game.lit)!=(i==old.game.lit)||(i==focus)!=(i==oldFocus))drawPad(i,f.game.lit,focus);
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
    inputQueue=osMessageQueueNew(4,sizeof(BitInput),NULL);frameQueue=osMessageQueueNew(2,sizeof(BitFrame),NULL);
    if(!inputQueue||!frameQueue)Error_Handler();
    if(!osThreadNew(InputTask,NULL,&inputAttr)||!osThreadNew(GameTask,NULL,&gameAttr)||!osThreadNew(RenderTask,NULL,&renderAttr))Error_Handler();
    if(osKernelStart()!=osOK)Error_Handler();
    while(1){}
}
