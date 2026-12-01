#include "main.h"
#include "boot_visual.h"
#define LCD_CS_GPIO_Port GPIOC
#define LCD_CS_Pin GPIO_PIN_2
#define LCD_RDX_GPIO_Port GPIOD
#define LCD_RDX_Pin GPIO_PIN_12
#define LCD_WRX_GPIO_Port GPIOD
#define LCD_WRX_Pin GPIO_PIN_13
static SPI_HandleTypeDef visual_spi;
static LTDC_HandleTypeDef hltdc;
static uint8_t visual_ready, visual_attempted;
static uint32_t last_percent;
static const char *last_stage;
#define FB ((volatile uint16_t *)0xD0000000U)
#define BG 0x0082U
#define GRID 0x0184U
#define GREEN 0x37E9U
#define WHITE 0xEFFFU
#define DIM 0x1B28U
/*
 * Envía un byte al ILI9341 mediante SPI5.
 *
 * is_data = 0: comando
 * is_data = 1: dato
 */
static HAL_StatusTypeDef ILI9341_SendByte(
    uint8_t value,
    uint8_t is_data)
{
    HAL_StatusTypeDef status;

    /* Seleccionar comando o dato */
    HAL_GPIO_WritePin(
        LCD_WRX_GPIO_Port,
        LCD_WRX_Pin,
        is_data ? GPIO_PIN_SET : GPIO_PIN_RESET
    );

    /* Seleccionar pantalla */
    HAL_GPIO_WritePin(
        LCD_CS_GPIO_Port,
        LCD_CS_Pin,
        GPIO_PIN_RESET
    );

    /* Transmitir byte */
    status = HAL_SPI_Transmit(
        &visual_spi,
        &value,
        1,
        100
    );

    /* Deseleccionar pantalla */
    HAL_GPIO_WritePin(
        LCD_CS_GPIO_Port,
        LCD_CS_Pin,
        GPIO_PIN_SET
    );

    /* Dejar WRX en modo datos */
    HAL_GPIO_WritePin(
        LCD_WRX_GPIO_Port,
        LCD_WRX_Pin,
        GPIO_PIN_SET
    );

    return status;
}

/* Enviar comando */
static HAL_StatusTypeDef ILI9341_WriteCommand(uint8_t command)
{
    return ILI9341_SendByte(command, 0);
}

/* Enviar dato */
static HAL_StatusTypeDef ILI9341_WriteData(uint8_t data)
{
    return ILI9341_SendByte(data, 1);
}


/* Configuración de un registro ILI9341 */
typedef struct
{
    uint8_t command;
    uint8_t length;
    uint8_t data[15];
} ILI9341_RegisterConfig;

/* Envía una secuencia de registros por SPI5 */
static HAL_StatusTypeDef ILI9341_SendSequence(
    const ILI9341_RegisterConfig *sequence,
    uint32_t count)
{
    HAL_StatusTypeDef status;

    for (uint32_t i = 0; i < count; i++)
    {
        status = ILI9341_WriteCommand(
            sequence[i].command
        );

        if (status != HAL_OK)
            return status;

        for (uint32_t j = 0; j < sequence[i].length; j++)
        {
            status = ILI9341_WriteData(
                sequence[i].data[j]
            );

            if (status != HAL_OK)
                return status;
        }
    }

    return HAL_OK;
}

/* Inicialización del LCD integrado STM32F429I-DISC1 */
static HAL_StatusTypeDef ILI9341_Init(void)
{
    HAL_StatusTypeDef status;

    /* Alimentación, temporización e interfaz RGB */
    static const ILI9341_RegisterConfig setup[] =
    {
        {0xCA, 3, {0xC3, 0x08, 0x50}},
        {0xCF, 3, {0x00, 0xC1, 0x30}},
        {0xED, 4, {0x64, 0x03, 0x12, 0x81}},
        {0xE8, 3, {0x85, 0x00, 0x78}},
        {0xCB, 5, {0x39, 0x2C, 0x00, 0x34, 0x02}},
        {0xF7, 1, {0x20}},
        {0xEA, 2, {0x00, 0x00}},

        /* Control de refresco y pantalla */
        {0xB1, 2, {0x00, 0x1B}},
        {0xB6, 2, {0x0A, 0xA2}},

        /* Alimentación y VCOM */
        {0xC0, 1, {0x10}},
        {0xC1, 1, {0x10}},
        {0xC5, 2, {0x45, 0x15}},
        {0xC7, 1, {0x90}},

        /* Orientación y gamma */
        {0x36, 1, {0xC8}},
        {0xF2, 1, {0x00}},

        /* Interfaz RGB desde LTDC */
        {0xB0, 1, {0xC2}},
        {0xB6, 4, {0x0A, 0xA7, 0x27, 0x04}},

        /* Columnas: 0 a 239 */
        {0x2A, 4, {0x00, 0x00, 0x00, 0xEF}},

        /* Filas: 0 a 319 */
        {0x2B, 4, {0x00, 0x00, 0x01, 0x3F}},

        /* Control de interfaz */
        {0xF6, 3, {0x01, 0x00, 0x06}},
        {0x2C, 0, {0}}
    };

    /* Corrección gamma */
    static const ILI9341_RegisterConfig gamma[] =
    {
        {0x26, 1, {0x01}},

        {0xE0, 15, {
            0x0F, 0x29, 0x24, 0x0C, 0x0E,
            0x09, 0x4E, 0x78, 0x3C, 0x09,
            0x13, 0x05, 0x17, 0x11, 0x00
        }},

        {0xE1, 15, {
            0x00, 0x16, 0x1B, 0x04, 0x11,
            0x07, 0x31, 0x33, 0x42, 0x05,
            0x0C, 0x0A, 0x28, 0x2F, 0x0F
        }}
    };

    /* Estado seguro de los pines de control */
    HAL_GPIO_WritePin(
        LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET
    );

    HAL_GPIO_WritePin(
        LCD_WRX_GPIO_Port, LCD_WRX_Pin, GPIO_PIN_SET
    );

    HAL_GPIO_WritePin(
        LCD_RDX_GPIO_Port, LCD_RDX_Pin, GPIO_PIN_SET
    );

    HAL_Delay(5);

    /* Configuración principal */
    status = ILI9341_SendSequence(
        setup, sizeof(setup) / sizeof(setup[0])
    );

    if (status != HAL_OK)
        return status;

    HAL_Delay(200);

    /* Configuración gamma */
    status = ILI9341_SendSequence(
        gamma, sizeof(gamma) / sizeof(gamma[0])
    );

    if (status != HAL_OK)
        return status;

    /* Salir del modo de suspensión */
    status = ILI9341_WriteCommand(0x11);

    if (status != HAL_OK)
        return status;

    HAL_Delay(200);

    /* Encender pantalla */
    status = ILI9341_WriteCommand(0x29);

    if (status != HAL_OK)
        return status;

    /* Preparar escritura de memoria */
    return ILI9341_WriteCommand(0x2C);
}


static const uint8_t glyph[128][5]={
[32]={0x0,0x0,0x0,0x0,0x0},
[65]={0x7e,0x11,0x11,0x11,0x7e},
[66]={0x7f,0x49,0x49,0x49,0x36},
[67]={0x3e,0x41,0x41,0x41,0x22},
[68]={0x7f,0x41,0x41,0x22,0x1c},
[69]={0x7f,0x49,0x49,0x49,0x41},
[70]={0x7f,0x9,0x9,0x9,0x1},
[71]={0x3e,0x41,0x49,0x49,0x7a},
[72]={0x7f,0x8,0x8,0x8,0x7f},
[73]={0x0,0x41,0x7f,0x41,0x0},
[74]={0x20,0x40,0x41,0x3f,0x1},
[75]={0x7f,0x8,0x14,0x22,0x41},
[76]={0x7f,0x40,0x40,0x40,0x40},
[77]={0x7f,0x2,0xc,0x2,0x7f},
[78]={0x7f,0x4,0x8,0x10,0x7f},
[79]={0x3e,0x41,0x41,0x41,0x3e},
[80]={0x7f,0x9,0x9,0x9,0x6},
[81]={0x3e,0x41,0x51,0x21,0x5e},
[82]={0x7f,0x9,0x19,0x29,0x46},
[83]={0x46,0x49,0x49,0x49,0x31},
[84]={0x1,0x1,0x7f,0x1,0x1},
[85]={0x3f,0x40,0x40,0x40,0x3f},
[86]={0x1f,0x20,0x40,0x20,0x1f},
[87]={0x3f,0x40,0x38,0x40,0x3f},
[88]={0x63,0x14,0x8,0x14,0x63},
[89]={0x7,0x8,0x70,0x8,0x7},
[90]={0x61,0x51,0x49,0x45,0x43},
[48]={0x3e,0x51,0x49,0x45,0x3e},
[49]={0x0,0x42,0x7f,0x40,0x0},
[50]={0x42,0x61,0x51,0x49,0x46},
[51]={0x21,0x41,0x45,0x4b,0x31},
[52]={0x18,0x14,0x12,0x7f,0x10},
[53]={0x27,0x45,0x45,0x45,0x39},
[54]={0x3c,0x4a,0x49,0x49,0x30},
[55]={0x1,0x71,0x9,0x5,0x3},
[56]={0x36,0x49,0x49,0x49,0x36},
[57]={0x6,0x49,0x49,0x29,0x1e},
[37]={0x23,0x13,0x8,0x64,0x62},
[45]={0x8,0x8,0x8,0x8,0x8},
[46]={0x0,0x60,0x60,0x0,0x0},
};
static void rect(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t c){
    if(x>=320U || y>=240U)return;
    if(w>320U-x)w=320U-x; if(h>240U-y)h=240U-y;
    for(unsigned i=x;i<x+w;i++)for(unsigned j=y;j<y+h;j++) FB[i*240U+239U-j]=c;
}
static void center(const char *s,unsigned y,unsigned scale,uint16_t color){
    unsigned len=0;while(s[len])len++;
    unsigned x=(len*6U*scale<=320U)?(320U-len*6U*scale)/2U:0U;
    for(unsigned i=0;i<len;i++,x+=6U*scale){
       unsigned ch=(uint8_t)s[i]; if(ch>=128U)continue;
       for(unsigned a=0;a<5;a++)for(unsigned b=0;b<7;b++)if(glyph[ch][a]&(1U<<b))rect(x+a*scale,y+b*scale,scale,scale,color);
    }
}
static const char *game_title(uint32_t game){
    switch(game){case 1:return "CYBER VIRUS";case 2:return "BEAT RUSH";case 3:return "BIT BY BIT";case 4:return "JUMP.EXE";case 5:return "POP PROTOCOL";case 6:return "TICDOGCAT";case 7:return "RUN404";case 8:return "DATA WORM";case 9:return "PIXEL RALLY";case 10:return "GLITCH GALAXY";default:return "GAME";}
}
static void frame(uint32_t game){
    rect(0,0,320,240,BG);
    for(unsigned x=0;x<320;x+=20)rect(x,0,1,240,GRID);
    for(unsigned y=0;y<240;y+=20)rect(0,y,320,1,GRID);
    rect(12,12,296,2,GREEN);rect(12,226,296,2,GREEN);rect(12,12,2,32,GREEN);rect(306,12,2,32,GREEN);rect(12,196,2,32,GREEN);rect(306,196,2,32,GREEN);
    center("GAME BOY",27,2,GREEN);
    rect(140,54,40,37,DIM);rect(144,58,32,29,GREEN);rect(147,61,26,23,BG);rect(153,66,14,13,GREEN);
    for(unsigned i=0;i<4;i++){rect(144+i*9,48,3,7,GREEN);rect(144+i*9,91,3,7,GREEN);}
    center(game_title(game),112,3,WHITE);
    rect(28,157,264,22,DIM);rect(30,159,260,18,BG);
    center("NO APAGUES LA CONSOLA",214,1,DIM);
}
void BootVisual_Update(uint32_t percent,const char *stage){
    if(!visual_ready)return;
    if(percent>100U)percent=100U;
    if(percent==last_percent && stage==last_stage)return;
    last_percent=percent;last_stage=stage;
    rect(16,135,288,17,BG);center(stage,136,2,GREEN);
    for(unsigned i=0;i<25;i++)rect(34+i*10,163,8,10,(i*4+4<=percent)?GREEN:DIM);
    char number[5];unsigned k=0;if(percent==100U)number[k++]='1';if(percent>=10U)number[k++]=(char)('0'+(percent/10U)%10U);number[k++]=(char)('0'+percent%10U);number[k++]='%';number[k]=0;
    rect(116,184,88,20,BG);center(number,186,2,WHITE);__DSB();
}
static uint8_t visual_ltdc_init(void){
    GPIO_InitTypeDef GPIO_InitStruct={0};
    RCC_PeriphCLKInitTypeDef clock={0};
    uint32_t m=RCC->PLLCFGR & RCC_PLLCFGR_PLLM;
    if(m!=8U && m!=16U)return 0;
    clock.PeriphClockSelection=RCC_PERIPHCLK_LTDC;
    clock.PLLSAI.PLLSAIN=192;clock.PLLSAI.PLLSAIR=4;
    clock.PLLSAIDivR=(m==8U)?RCC_PLLSAIDIVR_16:RCC_PLLSAIDIVR_8;
    if(HAL_RCCEx_PeriphCLKConfig(&clock)!=HAL_OK)return 0;
    LTDC_LayerCfgTypeDef pLayerCfg={0};
    /* LTDC clock enable */
    __HAL_RCC_LTDC_CLK_ENABLE();

    __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    /**LTDC GPIO Configuration
    PF10     ------> LTDC_DE
    PA3     ------> LTDC_B5
    PA4     ------> LTDC_VSYNC
    PA6     ------> LTDC_G2
    PB0     ------> LTDC_R3
    PB1     ------> LTDC_R6
    PB10     ------> LTDC_G4
    PB11     ------> LTDC_G5
    PG6     ------> LTDC_R7
    PG7     ------> LTDC_CLK
    PC6     ------> LTDC_HSYNC
    PC7     ------> LTDC_G6
    PA11     ------> LTDC_R4
    PA12     ------> LTDC_R5
    PC10     ------> LTDC_R2
    PD3     ------> LTDC_G7
    PD6     ------> LTDC_B2
    PG10     ------> LTDC_G3
    PG11     ------> LTDC_B3
    PG12     ------> LTDC_B4
    PB8     ------> LTDC_B6
    PB9     ------> LTDC_B7
    */
    GPIO_InitStruct.Pin = GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF14_LTDC;
    HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_6|GPIO_PIN_11
                          |GPIO_PIN_12;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF14_LTDC;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF9_LTDC;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_8|GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF14_LTDC;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_6|GPIO_PIN_7|GPIO_PIN_11;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF14_LTDC;
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_6|GPIO_PIN_7|GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF14_LTDC;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_3|GPIO_PIN_6;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF14_LTDC;
    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_10|GPIO_PIN_12;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF9_LTDC;
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);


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
    return 0;
  }
  pLayerCfg.WindowX0 = 0;
  pLayerCfg.WindowX1 = 240;
  pLayerCfg.WindowY0 = 0;
  pLayerCfg.WindowY1 = 320;
  pLayerCfg.PixelFormat = LTDC_PIXEL_FORMAT_RGB565;
  pLayerCfg.Alpha = 255;
  pLayerCfg.Alpha0 = 0;
  pLayerCfg.BlendingFactor1 = LTDC_BLENDING_FACTOR1_CA;
  pLayerCfg.BlendingFactor2 = LTDC_BLENDING_FACTOR2_CA;
  pLayerCfg.FBStartAdress = 0xD0000000;
  pLayerCfg.ImageWidth = 240;
  pLayerCfg.ImageHeight = 320;
  pLayerCfg.Backcolor.Blue = 0;
  pLayerCfg.Backcolor.Green = 0;
  pLayerCfg.Backcolor.Red = 0;
  if (HAL_LTDC_ConfigLayer(&hltdc, &pLayerCfg, 0) != HAL_OK)
  {
    return 0;
  }

    return 1;
}
static uint8_t visual_spi_init(void){
    GPIO_InitTypeDef g={0};
    __HAL_RCC_GPIOC_CLK_ENABLE();__HAL_RCC_GPIOD_CLK_ENABLE();__HAL_RCC_GPIOF_CLK_ENABLE();__HAL_RCC_SPI5_CLK_ENABLE();
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_2,GPIO_PIN_SET);HAL_GPIO_WritePin(GPIOD,GPIO_PIN_12|GPIO_PIN_13,GPIO_PIN_SET);
    g.Mode=GPIO_MODE_OUTPUT_PP;g.Pull=GPIO_NOPULL;g.Speed=GPIO_SPEED_FREQ_HIGH;
    g.Pin=GPIO_PIN_2;HAL_GPIO_Init(GPIOC,&g);g.Pin=GPIO_PIN_12|GPIO_PIN_13;HAL_GPIO_Init(GPIOD,&g);
    g.Mode=GPIO_MODE_AF_PP;g.Alternate=GPIO_AF5_SPI5;g.Pin=GPIO_PIN_7|GPIO_PIN_9;HAL_GPIO_Init(GPIOF,&g);
    visual_spi.Instance=SPI5;visual_spi.Init.Mode=SPI_MODE_MASTER;visual_spi.Init.Direction=SPI_DIRECTION_2LINES;
    visual_spi.Init.DataSize=SPI_DATASIZE_8BIT;visual_spi.Init.CLKPolarity=SPI_POLARITY_LOW;visual_spi.Init.CLKPhase=SPI_PHASE_1EDGE;
    visual_spi.Init.NSS=SPI_NSS_SOFT;visual_spi.Init.BaudRatePrescaler=SPI_BAUDRATEPRESCALER_16;visual_spi.Init.FirstBit=SPI_FIRSTBIT_MSB;
    visual_spi.Init.TIMode=SPI_TIMODE_DISABLE;visual_spi.Init.CRCCalculation=SPI_CRCCALCULATION_DISABLE;visual_spi.Init.CRCPolynomial=10;
    return HAL_SPI_Init(&visual_spi)==HAL_OK;
}
void BootVisual_Start(uint32_t game){
    if(visual_attempted)return;visual_attempted=1;
    // SDRAM was already tested by bootloader. Framebuffer ends at D00257FF.
    frame(game);
    if(!visual_ltdc_init() || !visual_spi_init() || ILI9341_Init()!=HAL_OK){BootVisual_Stop();return;}
    visual_ready=1;last_percent=101U;last_stage=0;
    BootVisual_Update(5U,"INICIANDO SD");
}
void BootVisual_Fail(uint32_t code){
    if(!visual_ready)return;
    rect(16,135,288,70,BG);center("ERROR DE CARGA",139,2,0xFBE0);
    char label[9]="COD 00";label[4]=(char)('0'+(code/10U)%10U);label[5]=(char)('0'+code%10U);
    center(label,166,2,WHITE);center("REGRESANDO AL MENU",192,1,GREEN);__DSB();HAL_Delay(1200);
}
void BootVisual_Stop(void){
    if(!visual_attempted)return;
    visual_ready=0;
    if((RCC->APB2ENR & RCC_APB2ENR_LTDCEN)!=0U){__HAL_RCC_LTDC_FORCE_RESET();__HAL_RCC_LTDC_RELEASE_RESET();__HAL_RCC_LTDC_CLK_DISABLE();}
    if((RCC->APB2ENR & RCC_APB2ENR_SPI5EN)!=0U){__HAL_RCC_SPI5_FORCE_RESET();__HAL_RCC_SPI5_RELEASE_RESET();__HAL_RCC_SPI5_CLK_DISABLE();}
    __HAL_RCC_PLLSAI_DISABLE();
}
