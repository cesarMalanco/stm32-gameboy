
#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <stdint.h>

#define GFX_WIDTH  240U
#define GFX_HEIGHT 320U

/* Colores RGB565 */
#define GFX_BLACK  0x0000U
#define GFX_WHITE  0xFFFFU
#define GFX_RED    0xF800U
#define GFX_GREEN  0x07E0U
#define GFX_BLUE   0x001FU
#define GFX_YELLOW 0xFFE0U

/* Rellenar toda la pantalla */
void GFX_FillScreen(uint16_t color);

/* Dibujar un rectángulo sólido */
void GFX_FillRect(
    uint16_t x,
    uint16_t y,
    uint16_t width,
    uint16_t height,
    uint16_t color
);

#endif
