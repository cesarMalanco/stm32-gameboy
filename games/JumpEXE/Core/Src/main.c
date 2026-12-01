/* Jump.exe / vertical platformer - Game Boy STM32F429I-DISC1. */
#include "main.h"
#include "cmsis_os.h"
#include "beat_lcd.h"
#include "jump_assets.h"
#include "jump_game.h"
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

/* Navigation and inputs use the original Pixel Rally peripheral setup. */
typedef enum { GAME_MODE_TOUCH_ONLY=0, GAME_MODE_JOYSTICK_BUTTON=1 } GameMode;
typedef enum { UI_PLAY, UI_PAUSE, UI_RESULT, UI_MODE } UiScreen;
static volatile GameMode gameMode=GAME_MODE_TOUCH_ONLY;
static volatile UiScreen uiScreen=UI_MODE;
#define INK 0xFF733650UL
#define WHITE 0xFFFFF9EFUL
#define ROSE 0xFFD64E87UL
#define NAVY 0xFF34446CUL
#define CREAM 0xFFFFEED3UL
#define FB0 ((volatile uint32_t *)BEAT_LCD_FB)
#define FB1 ((volatile uint32_t *)0xD0080000UL)
/* LCD driver and hardware init retained. Render targets use physical 240x320 layout. */
static volatile uint32_t *drawFB=FB0;
extern const uint16_t LCD_Font7x10[];
extern const uint16_t LCD_Font16x26[];
static void pixel(int x,int y,uint32_t c){if((unsigned)x<320U&&(unsigned)y<240U)drawFB[(unsigned)x*240U+239U-(unsigned)y]=c;}
static void rect(int x,int y,int w,int h,uint32_t c){
    int x1=x+w,y1=y+h;if(x<0)x=0;if(y<0)y=0;if(x1>320)x1=320;if(y1>240)y1=240;if(x>=x1||y>=y1)return;
    for(int xx=x;xx<x1;xx++){volatile uint32_t *p=drawFB+xx*240+240-y1;for(int yy=y;yy<y1;yy++)*p++=c;}
}
static void text(int x,int y,const char *s,uint32_t c,int big){
    int w=big?16:7,h=big?26:10;const uint16_t *font=big?LCD_Font16x26:LCD_Font7x10;
    for(;*s;s++,x+=w){unsigned ch=(unsigned char)*s;if(ch<32||ch>126)continue;
        for(int j=0;j<h;j++){uint16_t bits=font[(ch-32)*h+j];for(int i=0;i<w;i++)if((bits<<i)&0x8000U)pixel(x+i,y+j,c);}}
}
static void centered(int y,const char*s,uint32_t c,int big){text((320-(int)strlen(s)*(big?16:7))/2,y,s,c,big);}
static void shadow(int y,const char*s,uint32_t c,int big){text((320-(int)strlen(s)*(big?16:7))/2+1,y+1,s,WHITE,big);centered(y,s,c,big);}
static void restore(int bg,int x,int y,int w,int h){
    int x1=x+w,y1=y+h;if(x<0)x=0;if(y<0)y=0;if(x1>320)x1=320;if(y1>240)y1=240;if(x>=x1||y>=y1)return;
    const JumpBackground *b=&jump_backgrounds[bg];
    for(int xx=x;xx<x1;xx++){unsigned start=xx*240+240-y1;volatile uint32_t *p=drawFB+start;const uint8_t *idx=b->pixels+start;for(int yy=y;yy<y1;yy++)*p++=b->palette[*idx++];}
}
static void image(int bg){restore(bg,0,0,320,240);}
static void sprite(int id,int x,int y){const JumpSprite *s=&jump_sprites[id];
    for(int xx=0;xx<s->w;xx++){int dx=x+xx;if((unsigned)dx>=320U)continue;
        for(int yy=0;yy<s->h;yy++){int dy=y+yy;if((unsigned)dy>=240U)continue;uint32_t c=s->pixels[yy*s->w+xx];if(c)drawFB[dx*240+239-dy]=c;}}
}
static void outline(int x,int y,int w,int h,uint32_t c){rect(x,y,w,2,c);rect(x,y+h-2,w,2,c);rect(x,y,2,h,c);rect(x+w-2,y,2,h,c);}
static void modeScreen(uint8_t choice){
    image(2);shadow(37,"JUMP.EXE",INK,1);shadow(90,"SELECCIONA UN MODO",INK,0);
    outline(27+144*choice,121,121,94,WHITE);outline(29+144*choice,123,117,90,ROSE);
    text(70,160,"TOUCH",INK,0);text(201,153,"JOYSTICK",INK,0);text(204,169,"+ BOTON",INK,0);
}
static void Beat_ExitToMenu(void){HAL_TIM_PWM_Stop(&htim3,TIM_CHANNEL_3);HAL_GPIO_WritePin(LED_OK_GPIO_Port,LED_OK_Pin,GPIO_PIN_RESET);HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,GPIO_PIN_RESET);NVIC_SystemReset();}
static uint8_t readJoy(uint16_t *x,uint16_t *y){uint8_t ok=0;*x=*y=2048;
    if(HAL_ADC_Start(&hadc1)==HAL_OK){if(HAL_ADC_PollForConversion(&hadc1,10)==HAL_OK){*x=(uint16_t)HAL_ADC_GetValue(&hadc1);if(HAL_ADC_PollForConversion(&hadc1,10)==HAL_OK){*y=(uint16_t)HAL_ADC_GetValue(&hadc1);ok=1;}}HAL_ADC_Stop(&hadc1);}return ok;
}
/* One press per gesture, retain position while FIFO refills, flush on release. */
typedef struct {uint16_t x,y,jx,jy;uint8_t touch,button,joyValid;uint32_t touchSerial,buttonSerial;} JumpInput;
typedef struct {JumpInput v;uint8_t armed,clean,raw,buttonArmed;uint32_t since;} Sampler;
static void sample(Sampler *s,uint8_t touchEnabled,uint8_t joyEnabled){
    JumpInput *v=&s->v;uint32_t now=HAL_GetTick();
    uint8_t b=HAL_GPIO_ReadPin(BTN_HIT_GPIO_Port,BTN_HIT_Pin)==GPIO_PIN_RESET;
    if(b!=s->raw){s->raw=b;s->since=now;}
    if(now-s->since>=25U){v->button=s->raw;if(!v->button)s->buttonArmed=1;else if(s->buttonArmed){s->buttonArmed=0;v->buttonSerial++;}}
    if(touchEnabled){uint8_t touched=0;uint16_t x,y;
        if(STMPE811_IsTouched(&touched)==HAL_OK){
            if(!touched){v->touch=0;if(!s->clean&&STMPE811_ClearFIFO()==HAL_OK)s->clean=1;s->armed=s->clean;}
            else if(s->armed && Beat_ReadTouch(&x,&y)){if(!v->touch)v->touchSerial++;v->touch=1;v->x=x;v->y=y;s->clean=0;}
        }
    }else{v->touch=0;s->armed=0;s->clean=0;}
    v->joyValid=0;v->jx=v->jy=2048;
    if(joyEnabled)v->joyValid=readJoy(&v->jx,&v->jy);
}
static int modeHit(uint16_t x,uint16_t y){if(y<121||y>215)return -1;if(x>=27&&x<=148)return 0;if(x>=171&&x<=292)return 1;return -1;}
static uint8_t neutral(uint16_t v){return v>=1600&&v<=2450;}
static void Beat_RunMenu(void){
    Sampler s={0};uint32_t ts=0,bs=0;uint8_t screen=0,choice=0,joyLatch=1,gate=0;
    image(0);shadow(220,"PRESS TO START",INK,0);__DSB();
    for(;;){if(Beat_UserExitPressed())Beat_ExitToMenu();sample(&s,1,1);JumpInput *v=&s.v;
        uint8_t tap=v->touchSerial!=ts,button=v->buttonSerial!=bs;ts=v->touchSerial;bs=v->buttonSerial;
        if(!gate){if(!v->touch&&!v->button)gate=1;tap=button=0;}
        if(screen<2&&(tap||button)){screen++;gate=0;joyLatch=1;if(screen==1){image(1);shadow(226,"TOCA O PULSA PARA SEGUIR",INK,0);}else modeScreen(choice);__DSB();Beat_MenuBeep(1500,100);}
        else if(screen==2){
            int next=-1;uint8_t confirm=button;
            if(v->joyValid){if(neutral(v->jx))joyLatch=0;else if(!joyLatch){next=v->jx<1600?0:1;joyLatch=1;}}
            if(tap){int h=modeHit(v->x,v->y);if(h>=0){next=h;confirm=1;}}
            if(next>=0&&choice!=(uint8_t)next){choice=(uint8_t)next;modeScreen(choice);__DSB();if(!confirm)Beat_MenuBeep(1200,65);}
            if(confirm){gameMode=(GameMode)choice;Beat_MenuBeep(1800,120);screen=3;}
        }else if(screen==3&&!v->touch&&!v->button&&!s.raw&&(!v->joyValid||neutral(v->jx))){(void)STMPE811_ClearFIFO();return;}
        HAL_Delay(5);
    }
}

typedef struct {JumpGame game; uint8_t screen,choice,mode;} JumpFrame;
static osMessageQueueId_t inputQueue,frameQueue;
static const osThreadAttr_t inputAttr={.name="InputTask",.stack_size=1536,.priority=osPriorityAboveNormal};
static const osThreadAttr_t gameAttr={.name="GameTask",.stack_size=3072,.priority=osPriorityNormal};
static const osThreadAttr_t renderAttr={.name="RenderTask",.stack_size=4096,.priority=osPriorityNormal};
static uint32_t buzzerUntil;static uint8_t buzzing;
static void sound(uint32_t hz,uint32_t ms){HAL_TIM_PWM_Stop(&htim3,TIM_CHANNEL_3);uint32_t p=1000000U/hz;__HAL_TIM_SET_AUTORELOAD(&htim3,p-1);__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_3,p/2);__HAL_TIM_SET_COUNTER(&htim3,0);htim3.Instance->EGR=TIM_EGR_UG;buzzing=HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_3)==HAL_OK;buzzerUntil=HAL_GetTick()+ms;}
static void updateSound(void){if(buzzing&&(int32_t)(HAL_GetTick()-buzzerUntil)>=0){HAL_TIM_PWM_Stop(&htim3,TIM_CHANNEL_3);buzzing=0;}}
static void InputTask(void *arg){(void)arg;Sampler s={0};
    for(;;){if(Beat_UserExitPressed())Beat_ExitToMenu();UiScreen u=uiScreen;GameMode m=gameMode;
        sample(&s,u!=UI_PLAY||m==GAME_MODE_TOUCH_ONLY,u!=UI_PLAY||m==GAME_MODE_JOYSTICK_BUTTON);
        if(osMessageQueuePut(inputQueue,&s.v,0,0)!=osOK){JumpInput stale;osMessageQueueGet(inputQueue,&stale,NULL,0);(void)osMessageQueuePut(inputQueue,&s.v,0,0);}
        osDelay(8);
    }
}
static void publish(const JumpFrame *f){if(osMessageQueuePut(frameQueue,f,0,0)!=osOK){JumpFrame stale;osMessageQueueGet(frameQueue,&stale,NULL,0);(void)osMessageQueuePut(frameQueue,f,0,0);}}
static void enter(JumpFrame *f,UiScreen u){f->screen=(uint8_t)u;f->choice=0;uiScreen=u;}
static void newGame(JumpFrame *f){Jump_Init(&f->game,HAL_GetTick()^f->game.rng);f->mode=gameMode;enter(f,UI_PLAY);HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,GPIO_PIN_RESET);HAL_GPIO_WritePin(LED_OK_GPIO_Port,LED_OK_Pin,GPIO_PIN_RESET);}
static float absf(float v){return v<0?-v:v;}
static float clampf(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
/* Menu hitboxes match rendered buttons, not the whole screen. */
static int menuHit(uint8_t u,uint16_t x,uint16_t y){
    if(u==UI_MODE)return modeHit(x,y);
    if(x<70||x>250)return -1;
    if(u==UI_PAUSE){if(y>=91&&y<=123)return 0;if(y>=133&&y<=165)return 1;if(y>=175&&y<=207)return 2;}
    if(u==UI_RESULT){if(y>=132&&y<=174)return 0;if(y>=180&&y<=222)return 1;}
    return -1;
}
static uint8_t pauseHit(uint16_t x,uint16_t y){return x>=248&&y<27;}
static void GameTask(void *arg){(void)arg;JumpFrame f={0};JumpInput in={.jx=2048,.jy=2048},sampled;
    newGame(&f);publish(&f);
    uint32_t ts=0,bs=0,last=osKernelGetTickCount(),drawTick=last,acc=0,guardUntil=last;
    uint8_t gate=0,joyLatch=1,targetValid=0;float target=160;
    for(;;){uint32_t now=osKernelGetTickCount();uint32_t elapsed=now-last;last=now;if(elapsed>50)elapsed=50;
        uint8_t changed=0,transition=0;updateSound();
        while(osMessageQueueGet(inputQueue,&sampled,NULL,0)==osOK){
            in=sampled;uint8_t tap=in.touchSerial!=ts,button=in.buttonSerial!=bs;ts=in.touchSerial;bs=in.buttonSerial;
            if(transition)continue; /* queued old-screen events cannot activate the new screen */
            if(!gate){
                if((int32_t)(now-guardUntil)>=0&&!in.touch&&!in.button&&(!in.joyValid||(neutral(in.jx)&&neutral(in.jy))))gate=1;
                continue;
            }
            if(f.screen!=UI_PLAY){
                int next=-1;uint8_t confirm=button;
                if(in.joyValid){uint16_t axis=f.screen==UI_MODE?in.jx:in.jy;
                    if(neutral(axis))joyLatch=0;
                    else if(!joyLatch){joyLatch=1;int n=(int)f.choice+(axis<1600?-1:1);int max=f.screen==UI_PAUSE?2:1;if(n>=0&&n<=max)next=n;}
                }
                if(tap){int h=menuHit(f.screen,in.x,in.y);if(h>=0){next=h;confirm=1;}}
                if(next>=0&&f.choice!=(uint8_t)next){f.choice=(uint8_t)next;changed=1;if(!confirm)sound(1200,65);}
                if(confirm){
                    if(f.screen==UI_MODE){gameMode=(GameMode)f.choice;newGame(&f);targetValid=0;}
                    else if(f.screen==UI_RESULT){if(f.choice==0){newGame(&f);targetValid=0;}else {enter(&f,UI_MODE);HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,GPIO_PIN_RESET);}}
                    else if(f.screen==UI_PAUSE){if(f.choice==0){if(f.game.phase==JUMP_PAUSED)f.game.phase=JUMP_PLAY;enter(&f,UI_PLAY);}else if(f.choice==1){newGame(&f);targetValid=0;}else enter(&f,UI_MODE);}
                    sound(1800,120);transition=changed=1;gate=0;joyLatch=1;guardUntil=now+150;acc=0;
                }
                continue;
            }
            if(f.mode==GAME_MODE_TOUCH_ONLY){
                if(tap&&pauseHit(in.x,in.y)){if(f.game.phase==JUMP_PLAY)f.game.phase=JUMP_PAUSED;enter(&f,UI_PAUSE);transition=changed=1;gate=0;joyLatch=1;guardUntil=now+150;acc=0;targetValid=0;sound(1200,65);continue;}
                if((tap||in.touch)&&in.y>=27){target=clampf((float)in.x,JUMP_MIN_X,JUMP_MAX_X);targetValid=1;
                    if(f.game.phase==JUMP_READY){Jump_Start(&f.game);changed=1;sound(1500,80);}}
            }else if(f.mode==GAME_MODE_JOYSTICK_BUTTON){
                if(button&&f.game.phase==JUMP_PLAY){f.game.phase=JUMP_PAUSED;enter(&f,UI_PAUSE);transition=changed=1;gate=0;joyLatch=1;guardUntil=now+150;acc=0;sound(1200,65);continue;}
                if(f.game.phase==JUMP_READY&&(button||(in.joyValid&&!neutral(in.jx)))){Jump_Start(&f.game);changed=1;sound(1500,80);}
            }
        }
        if(f.screen==UI_PLAY&&f.game.phase==JUMP_PLAY&&!transition){
            float move=0;
            if(gate&&f.mode==GAME_MODE_TOUCH_ONLY&&targetValid){float d=target-f.game.x;if(absf(d)>2.0f)move=clampf(d/18.0f,-1,1);}
            else if(gate&&f.mode==GAME_MODE_JOYSTICK_BUTTON&&in.joyValid){if(in.jx<1600)move=clampf(((float)in.jx-1600.0f)/1250.0f,-1,0);else if(in.jx>2450)move=clampf(((float)in.jx-2450.0f)/1250.0f,0,1);}
            acc+=elapsed;
            while(acc>=10){acc-=10;uint8_t ev=Jump_Step(&f.game,move);
                if(ev&JUMP_EVENT_LOST){sound(350,400);HAL_GPIO_WritePin(LED_ERROR_GPIO_Port,LED_ERROR_Pin,GPIO_PIN_SET);enter(&f,UI_RESULT);gate=0;joyLatch=1;guardUntil=now+250;acc=0;changed=1;break;}
                if(ev&JUMP_EVENT_STAR)sound(2200,150);else if(ev&JUMP_EVENT_LAND)sound(1100,45);
            }
        }else acc=0;
        if(changed||now-drawTick>=33U){publish(&f);drawTick=now;}
        osDelay(5);
    }
}
/* Render at ~30 Hz. Each back buffer tracks its own previous scene.
   Restore only old sprite rectangles, then draw new sprites. Swap on LTDC VBlank. */
typedef struct {int16_t x,y;uint8_t w,h;} DirtyRect;
typedef struct {uint8_t valid,screen,bg,choice,phase,dirtyCount;DirtyRect dirty[2*JUMP_PLATFORM_COUNT+2];uint32_t score,stars;} BufferState;
static void remember(BufferState *b,int id,int x,int y){const JumpSprite *s=&jump_sprites[id];if(b->dirtyCount<sizeof(b->dirty)/sizeof(b->dirty[0]))b->dirty[b->dirtyCount++]=(DirtyRect){(int16_t)x,(int16_t)y,s->w,s->h};sprite(id,x,y);}
static int screenY(const JumpGame *g,float y){return 240-(int)(y-g->camera+0.5f);}
static int playerSprite(const JumpGame *g){
    if(g->boost_ms)return SPR_BOOST;
    if(g->land_ms)return SPR_LAND;
    if(g->phase==JUMP_READY)return SPR_RISE;
    if(g->vy>=0)return g->air_ms<180?SPR_JUMP:SPR_RISE;
    /* Short falls keep the normal Kirby pose; the GIF starts only after
       the configured continuous descent threshold. */
    if(g->fall_ms<JUMP_PARACHUTE_MS)return SPR_RISE;
    /* Play the original frames 1.5x faster during the shorter descent. */
    uint32_t ms=((uint32_t)(g->fall_ms-JUMP_PARACHUTE_MS)*3U/2U)%2800U;
    for(int i=0;i<26;i++){if(ms<jump_fall_ms[i])return SPR_FALL0+i;ms-=jump_fall_ms[i];}
    return SPR_FALL0;
}
static void hud(const JumpFrame *f){char s[40];rect(0,0,320,26,NAVY);snprintf(s,sizeof(s),"SCORE %lu  *%lu",(unsigned long)f->game.score,(unsigned long)f->game.stars);text(8,8,s,WHITE,0);
    rect(248,2,70,22,ROSE);text(254,8,"PAUSE",WHITE,0);
}
static void buttonAt(int y,const char *s,uint8_t selected,int h){rect(70,y,180,h,INK);rect(72,y+2,176,h-4,selected?ROSE:CREAM);centered(y+(h-10)/2,s,selected?WHITE:INK,0);if(selected)outline(70,y,180,h,WHITE);}
static void resultScreen(const JumpFrame *f){char s[32];image(Jump_Background(&f->game));rect(48,24,224,99,CREAM);outline(48,24,224,99,INK);centered(37,"GAME OVER",INK,1);snprintf(s,sizeof(s),"SCORE: %lu",(unsigned long)f->game.score);centered(73,s,INK,0);snprintf(s,sizeof(s),"ESTRELLAS: %lu",(unsigned long)f->game.stars);centered(98,s,INK,0);buttonAt(132,"RESTART",f->choice==0,42);buttonAt(180,"EXIT",f->choice==1,42);}
static void pauseScreen(const JumpFrame *f){image(Jump_Background(&f->game));rect(70,34,180,44,CREAM);outline(70,34,180,44,INK);centered(43,"PAUSA",INK,1);buttonAt(91,"CONTINUAR",f->choice==0,32);buttonAt(133,"RESTART",f->choice==1,32);buttonAt(175,"EXIT",f->choice==2,32);}
static void drawFrame(const JumpFrame *f,BufferState *b){
    uint8_t bg=Jump_Background(&f->game);
    if(f->screen!=UI_PLAY){
        if(!b->valid||b->screen!=f->screen||b->choice!=f->choice){if(f->screen==UI_MODE)modeScreen(f->choice);else if(f->screen==UI_RESULT)resultScreen(f);else pauseScreen(f);}
        b->dirtyCount=0;
    }else{
        uint8_t full=!b->valid||b->screen!=UI_PLAY||b->bg!=bg||b->phase!=f->game.phase;
        if(full)image(bg);else for(uint8_t i=0;i<b->dirtyCount;i++){DirtyRect *r=&b->dirty[i];restore(bg,r->x,r->y,r->w,r->h);}
        b->dirtyCount=0;
        for(uint8_t i=0;i<f->game.count;i++){const JumpPlatform *p=&f->game.p[i];int y=screenY(&f->game,p->y),x=(int)(p->x+0.5f);
            if(y<240&&y+JUMP_PLATFORM_H>26)remember(b,SPR_PLATFORM,x-JUMP_PLATFORM_W/2,y);
            if(p->star){int sy=screenY(&f->game,p->y+20)-jump_sprites[SPR_STAR].h/2;if(sy<240&&sy+jump_sprites[SPR_STAR].h>26)remember(b,SPR_STAR,x-jump_sprites[SPR_STAR].w/2,sy);}
        }
        int id=playerSprite(&f->game);const JumpSprite *s=&jump_sprites[id];
        /* All poses anchored to feet, except boost trail extends below the body. */
        int y=screenY(&f->game,f->game.y)-s->h;if(id==SPR_BOOST)y+=s->h/2;
        remember(b,id,(int)(f->game.x+0.5f)-s->w/2,y);
        if(f->game.phase==JUMP_READY){rect(60,30,200,22,CREAM);centered(36,f->mode==GAME_MODE_TOUCH_ONLY?"TOCA PARA EMPEZAR":"MUEVE O PULSA PE3",INK,0);}
        hud(f);
    }
    b->valid=1;b->screen=f->screen;b->choice=f->choice;b->bg=bg;b->phase=f->game.phase;b->score=f->game.score;b->stars=f->game.stars;
}
static void RenderTask(void *arg){(void)arg;JumpFrame f,newer;BufferState state[2]={{0}};uint8_t back=1;
    for(;;){if(osMessageQueueGet(frameQueue,&f,NULL,osWaitForever)!=osOK)continue;while(osMessageQueueGet(frameQueue,&newer,NULL,0)==osOK)f=newer;
        drawFB=back?FB1:FB0;drawFrame(&f,&state[back]);__DSB();
        /* LTDC already initialized by Pixel Rally; reload only the framebuffer address. */
        LTDC_Layer1->CFBAR=(uint32_t)(uintptr_t)drawFB;LTDC->SRCR=LTDC_SRCR_VBR;
        /* Do not write the old front until vertical-blank reload completes. */
        uint32_t started=HAL_GetTick();while(LTDC->SRCR&LTDC_SRCR_VBR){if(HAL_GetTick()-started>100U){LTDC->SRCR=LTDC_SRCR_IMR;__DSB();uint32_t retry=HAL_GetTick();while(LTDC->SRCR&LTDC_SRCR_IMR){if(HAL_GetTick()-retry>20U)Error_Handler();osDelay(1);}break;}osDelay(1);}
        back^=1U;
    }
}
int main(void){
    __enable_irq();HAL_Init();SystemClock_Config();
    MX_GPIO_Init();MX_ADC1_Init();MX_FMC_Init();MX_LTDC_Init();MX_SPI5_Init();MX_TIM3_Init();MX_I2C3_Init();
    volatile uint32_t *test=(volatile uint32_t *)0xD0050000;*test=0xA5A55A5A;if(*test!=0xA5A55A5A)Error_Handler();
    test=FB1;*test=0x5AA5A55A;if(*test!=0x5AA5A55A)Error_Handler();
    if(BeatLCD_Init(&hspi5)!=HAL_OK||STMPE811_Init()!=HAL_OK)Error_Handler();
    Beat_RunMenu();
    if(osKernelInitialize()!=osOK)Error_Handler();
    inputQueue=osMessageQueueNew(12,sizeof(JumpInput),NULL);frameQueue=osMessageQueueNew(2,sizeof(JumpFrame),NULL);
    if(!inputQueue||!frameQueue)Error_Handler();
    if(!osThreadNew(InputTask,NULL,&inputAttr)||!osThreadNew(GameTask,NULL,&gameAttr)||!osThreadNew(RenderTask,NULL,&renderAttr))Error_Handler();
    if(osKernelStart()!=osOK)Error_Handler();while(1){}
}
