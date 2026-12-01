#ifndef BEAT_LCD_H
#define BEAT_LCD_H

#include "stm32f4xx_hal.h"
#include <stdint.h>

/* Dimensiones logicas: orientacion horizontal */
#define BEAT_LCD_WIDTH       320U
#define BEAT_LCD_HEIGHT      240U

/* Dimensiones fisicas de la pantalla */
#define BEAT_LCD_PHYS_WIDTH  240U
#define BEAT_LCD_PHYS_HEIGHT 320U

/* Direccion del framebuffer */
#define BEAT_LCD_FB          0xD0000000UL

/* Colores ARGB8888 para el framebuffer de LTDC */
#define BEAT_BLACK      0xFF080C1BUL
#define BEAT_WHITE      0xFFFFFFFFUL
#define BEAT_PINK       0xFFFF4CB8UL
#define BEAT_CYAN       0xFF35DDF4UL
#define BEAT_YELLOW     0xFFFFD166UL
#define BEAT_BLUE       0xFF253568UL

/* Inicializacion de pantalla */
HAL_StatusTypeDef BeatLCD_Init(SPI_HandleTypeDef *spi);

/* Funciones de dibujo */
void BeatLCD_Clear(uint32_t color);

void BeatLCD_Pixel(int16_t x, int16_t y, uint32_t color);

void BeatLCD_FillRect(int16_t x, int16_t y,
                      int16_t w, int16_t h,
                      uint32_t color);

void BeatLCD_Circle(int16_t xc, int16_t yc,
                    int16_t radius, uint32_t color);

void BeatLCD_Text(int16_t x, int16_t y,
                  const char *str, uint32_t color);

void BeatLCD_TextSmall(int16_t x, int16_t y,
                       const char *str, uint32_t color);

void BeatLCD_Image(const uint16_t *image);

#endif
