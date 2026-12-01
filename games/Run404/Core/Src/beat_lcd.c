/* BEAT RUSH LCD: adaptacion horizontal para LTDC + SDRAM.
   Resolucion logica: 320x240.
   Resolucion fisica: 240x320.
   Framebuffer ARGB8888.
*/

#include "beat_lcd.h"
#include "lcd_fonts.h"

#define LCD_CS_PORT GPIOC
#define LCD_CS_PIN  GPIO_PIN_2

#define LCD_DC_PORT GPIOD
#define LCD_DC_PIN  GPIO_PIN_13

#define LCD_RD_PORT GPIOD
#define LCD_RD_PIN  GPIO_PIN_12

static SPI_HandleTypeDef *lcd_spi;

static volatile uint32_t *const framebuffer =
    (volatile uint32_t *)BEAT_LCD_FB;


/* ===== COMUNICACION SPI ===== */

static HAL_StatusTypeDef lcd_write(
    uint8_t command,
    const uint8_t *bytes,
    uint16_t count)
{
    HAL_StatusTypeDef status;

    HAL_GPIO_WritePin(
        LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_RESET);

    HAL_GPIO_WritePin(
        LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_RESET);

    status = HAL_SPI_Transmit(
        lcd_spi, &command, 1, 200U);

    if (status == HAL_OK && count > 0U)
    {
        HAL_GPIO_WritePin(
            LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_SET);

        status = HAL_SPI_Transmit(
            lcd_spi, (uint8_t *)bytes, count, 500U);
    }

    HAL_GPIO_WritePin(
        LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_SET);

    HAL_GPIO_WritePin(
        LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_SET);

    return status;
}


#define CMD1(reg,a) \
    do { \
        const uint8_t d[] = {a}; \
        if (lcd_write(reg,d,1U) != HAL_OK) \
            return HAL_ERROR; \
    } while (0)

#define CMD2(reg,a,b) \
    do { \
        const uint8_t d[] = {a,b}; \
        if (lcd_write(reg,d,2U) != HAL_OK) \
            return HAL_ERROR; \
    } while (0)

#define CMD3(reg,a,b,c) \
    do { \
        const uint8_t d[] = {a,b,c}; \
        if (lcd_write(reg,d,3U) != HAL_OK) \
            return HAL_ERROR; \
    } while (0)

#define CMD4(reg,a,b,c,d) \
    do { \
        const uint8_t v[] = {a,b,c,d}; \
        if (lcd_write(reg,v,4U) != HAL_OK) \
            return HAL_ERROR; \
    } while (0)

#define CMD5(reg,a,b,c,d,e) \
    do { \
        const uint8_t v[] = {a,b,c,d,e}; \
        if (lcd_write(reg,v,5U) != HAL_OK) \
            return HAL_ERROR; \
    } while (0)


/* ===== INICIALIZACION LCD ===== */

HAL_StatusTypeDef BeatLCD_Init(SPI_HandleTypeDef *spi)
{
    if (spi == NULL)
        return HAL_ERROR;

    lcd_spi = spi;

    /* PD12 corresponde a LCD_RDX, no a RESET. */

    HAL_GPIO_WritePin(
        LCD_RD_PORT, LCD_RD_PIN, GPIO_PIN_SET);

    HAL_GPIO_WritePin(
        LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_SET);

    HAL_GPIO_WritePin(
        LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_SET);

    /* Configuracion original ILI9341 para RGB/LTDC */

    CMD3(0xCA,0xC3,0x08,0x50);
    CMD3(0xCF,0x00,0xC1,0x30);
    CMD4(0xED,0x64,0x03,0x12,0x81);
    CMD3(0xE8,0x85,0x00,0x78);
    CMD5(0xCB,0x39,0x2C,0x00,0x34,0x02);
    CMD1(0xF7,0x20);
    CMD2(0xEA,0x00,0x00);
    CMD2(0xB1,0x00,0x1B);
    CMD2(0xB6,0x0A,0xA2);
    CMD1(0xC0,0x10);
    CMD1(0xC1,0x10);
    CMD2(0xC5,0x45,0x15);
    CMD1(0xC7,0x90);
    CMD1(0x36,0xC8);
    CMD1(0xF2,0x00);

    /* Modo RGB para LTDC */

    CMD1(0xB0,0xC2);

    CMD4(0xB6,0x0A,0xA7,0x27,0x04);

    /* Dimensiones fisicas: 240x320 */

    CMD4(0x2A,0x00,0x00,0x00,0xEF);
    CMD4(0x2B,0x00,0x00,0x01,0x3F);

    CMD3(0xF6,0x01,0x00,0x06);

    if (lcd_write(0x2C,NULL,0U) != HAL_OK)
        return HAL_ERROR;

    HAL_Delay(200);

    CMD1(0x26,0x01);

    if (lcd_write(0x11,NULL,0U) != HAL_OK)
        return HAL_ERROR;

    HAL_Delay(200);

    if (lcd_write(0x29,NULL,0U) != HAL_OK)
        return HAL_ERROR;

    return HAL_OK;
}


/* ===== LIMPIAR PANTALLA ===== */

void BeatLCD_Clear(uint32_t color)
{
    uint32_t total =
        BEAT_LCD_PHYS_WIDTH * BEAT_LCD_PHYS_HEIGHT;

    for (uint32_t i = 0U; i < total; i++)
    {
        framebuffer[i] = color;
    }

    __DSB();
}


/* ===== DIBUJAR PIXEL HORIZONTAL ===== */

void BeatLCD_Pixel(
    int16_t x,
    int16_t y,
    uint32_t color)
{
    if (x < 0 || y < 0 ||
        x >= (int16_t)BEAT_LCD_WIDTH ||
        y >= (int16_t)BEAT_LCD_HEIGHT)
    {
        return;
    }

    /* Transformar coordenadas horizontales
       a coordenadas fisicas del framebuffer. */

    uint32_t index =
        (uint32_t)x * BEAT_LCD_PHYS_WIDTH +
        (BEAT_LCD_PHYS_WIDTH - 1U - (uint32_t)y);

    framebuffer[index] = color;
}


/* ===== RECTANGULO RELLENO ===== */

void BeatLCD_FillRect(
    int16_t x,
    int16_t y,
    int16_t w,
    int16_t h,
    uint32_t color)
{
    if (w <= 0 || h <= 0)
        return;

    int32_t x0 = x;
    int32_t y0 = y;
    int32_t x1 = (int32_t)x + w;
    int32_t y1 = (int32_t)y + h;

    /* Recortar a los limites de pantalla */

    if (x0 < 0)
        x0 = 0;

    if (y0 < 0)
        y0 = 0;

    if (x1 > (int32_t)BEAT_LCD_WIDTH)
        x1 = BEAT_LCD_WIDTH;

    if (y1 > (int32_t)BEAT_LCD_HEIGHT)
        y1 = BEAT_LCD_HEIGHT;

    if (x0 >= x1 || y0 >= y1)
        return;

    /* Escritura optimizada en direcciones consecutivas */

    for (int32_t xx = x0; xx < x1; xx++)
    {
        uint32_t index =
            (uint32_t)xx * BEAT_LCD_PHYS_WIDTH +
            (BEAT_LCD_PHYS_WIDTH - (uint32_t)y1);

        for (int32_t yy = y0; yy < y1; yy++)
        {
            framebuffer[index++] = color;
        }
    }
}


/* ===== CIRCULOS ===== */

void BeatLCD_Circle(
    int16_t xc,
    int16_t yc,
    int16_t radius,
    uint32_t color)
{
    if (radius < 0)
        return;

    int16_t x = radius;
    int16_t y = 0;
    int16_t err = 1 - radius;

    while (x >= y)
    {
        BeatLCD_Pixel(xc+x, yc+y, color);
        BeatLCD_Pixel(xc+y, yc+x, color);

        BeatLCD_Pixel(xc-y, yc+x, color);
        BeatLCD_Pixel(xc-x, yc+y, color);

        BeatLCD_Pixel(xc-x, yc-y, color);
        BeatLCD_Pixel(xc-y, yc-x, color);

        BeatLCD_Pixel(xc+y, yc-x, color);
        BeatLCD_Pixel(xc+x, yc-y, color);

        y++;

        if (err < 0)
        {
            err += 2*y + 1;
        }
        else
        {
            x--;
            err += 2*(y-x) + 1;
        }
    }
}


/* ===== TEXTO GRANDE 16x26 ===== */

void BeatLCD_Text(
    int16_t x,
    int16_t y,
    const char *str,
    uint32_t color)
{
    const LCD_FontDef_t *f = &LCD_Font_16x26;

    if (!str)
        return;

    for (; *str; str++, x += f->FontWidth)
    {
        unsigned char c = (unsigned char)*str;

        if (c < 32 || c > 126)
            continue;

        for (uint32_t row = 0; row < f->FontHeight; row++)
        {
            uint16_t bits =
                f->data[(c - 32U) * f->FontHeight + row];

            for (uint32_t col = 0; col < f->FontWidth; col++)
            {
                if ((bits << col) & 0x8000U)
                {
                    BeatLCD_Pixel(
                        x + col,
                        y + row,
                        color);
                }
            }
        }
    }
}


/* ===== TEXTO PEQUENO 7x10 ===== */

void BeatLCD_TextSmall(
    int16_t x,
    int16_t y,
    const char *str,
    uint32_t color)
{
    const LCD_FontDef_t *f = &LCD_Font_7x10;

    if (!str)
        return;

    for (; *str; str++, x += f->FontWidth)
    {
        unsigned char c = (unsigned char)*str;

        if (c < 32 || c > 126)
            continue;

        for (uint32_t row = 0; row < f->FontHeight; row++)
        {
            uint16_t bits =
                f->data[(c - 32U) * f->FontHeight + row];

            for (uint32_t col = 0; col < f->FontWidth; col++)
            {
                if ((bits << col) & 0x8000U)
                {
                    BeatLCD_Pixel(
                        x + col,
                        y + row,
                        color);
                }
            }
        }
    }
}


/* ===== IMAGEN RGB565 A ARGB8888 ===== */

void BeatLCD_Image(const uint16_t *image)
{
    if (image == NULL)
        return;

    /* Las imagenes originales son de 320x240 */

    for (uint32_t x = 0U; x < BEAT_LCD_WIDTH; x++)
    {
        for (uint32_t y = 0U; y < BEAT_LCD_HEIGHT; y++)
        {
            uint16_t pixel =
                image[y * BEAT_LCD_WIDTH + x];

            /* Extraer componentes RGB565 */

            uint32_t r = (pixel >> 11) & 0x1FU;
            uint32_t g = (pixel >> 5) & 0x3FU;
            uint32_t b = pixel & 0x1FU;

            /* Expandir componentes a 8 bits */

            r = (r << 3) | (r >> 2);
            g = (g << 2) | (g >> 4);
            b = (b << 3) | (b >> 2);

            /* Construir color ARGB8888 */

            uint32_t color =
                0xFF000000UL |
                (r << 16) |
                (g << 8) |
                b;

            BeatLCD_Pixel(x, y, color);
        }
    }

    __DSB();
}
