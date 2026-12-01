#include "graphics.h"

/* Framebuffer RGB565 ubicado en SDRAM */
#define GFX_FRAMEBUFFER_ADDRESS 0xD0000000UL

static volatile uint16_t * const framebuffer =
    (volatile uint16_t *)GFX_FRAMEBUFFER_ADDRESS;

/* Dibujar un rectángulo sólido */
void GFX_FillRect(
    uint16_t x,
    uint16_t y,
    uint16_t width,
    uint16_t height,
    uint16_t color)
{
    if (x >= GFX_WIDTH || y >= GFX_HEIGHT)
        return;

    if (width == 0U || height == 0U)
        return;

    uint32_t x_end = (uint32_t)x + width;
    uint32_t y_end = (uint32_t)y + height;

    /* Evitar escribir fuera de la pantalla */
    if (x_end > GFX_WIDTH)
        x_end = GFX_WIDTH;

    if (y_end > GFX_HEIGHT)
        y_end = GFX_HEIGHT;

    for (uint32_t py = y; py < y_end; py++)
    {
        for (uint32_t px = x; px < x_end; px++)
        {
            framebuffer[py * GFX_WIDTH + px] = color;
        }
    }
}

/* Rellenar toda la pantalla */
void GFX_FillScreen(uint16_t color)
{
    GFX_FillRect(
        0,
        0,
        GFX_WIDTH,
        GFX_HEIGHT,
        color
    );
}
