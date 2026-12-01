
#include "menu_images.h"
#include "stm32f4xx_hal.h"
#include <string.h>

/* ===== DIRECCIONES DE MEMORIA ===== */

#define LCD_FRAMEBUFFER_ADDR  0xD0000000UL

#define MENU1_BUFFER_ADDR     0xD0080000UL
#define MENU2_BUFFER_ADDR     0xD00B0000UL
#define MENU3_BUFFER_ADDR     0xD00E0000UL

/* Leer en bloques para controlar la transferencia */
#define MENU_READ_CHUNK_SIZE  4096U

/* ===== ESTADO INTERNO ===== */

static const uint32_t menu_addresses[MENU_TOTAL_PAGES] =
{
    MENU1_BUFFER_ADDR,
    MENU2_BUFFER_ADDR,
    MENU3_BUFFER_ADDR
};

static uint8_t menu_loaded[MENU_TOTAL_PAGES] = {0};

/* ===== CARGAR IMAGEN DESDE MICROSD ===== */

FRESULT MenuImages_Load(
    uint8_t page,
    const char *filename)
{
    /* Validar parametros */
    if (page < 1U ||
        page > MENU_TOTAL_PAGES ||
        filename == NULL)
    {
        return FR_INVALID_PARAMETER;
    }

    uint8_t index = page - 1U;

    /* Marcar la pagina como no cargada */
    menu_loaded[index] = 0U;

    FIL file;

    /* Abrir el archivo en modo lectura */
    FRESULT result = f_open(
        &file,
        filename,
        FA_READ
    );

    if (result != FR_OK)
    {
        return result;
    }

    /* Comprobar dimensiones esperadas */
    if (f_size(&file) != MENU_IMAGE_SIZE)
    {
        f_close(&file);
        return FR_INVALID_PARAMETER;
    }

    /* Direccion de SDRAM de esta pagina */
    uint8_t *destination =
        (uint8_t *)(uintptr_t)menu_addresses[index];

    uint32_t total_read = 0U;

    /* Leer toda la imagen en bloques */
    while (total_read < MENU_IMAGE_SIZE)
    {
        UINT bytes_read = 0U;

        UINT remaining =
            MENU_IMAGE_SIZE - total_read;

        UINT chunk = (remaining > MENU_READ_CHUNK_SIZE)
            ? MENU_READ_CHUNK_SIZE
            : remaining;

        result = f_read(
            &file,
            destination + total_read,
            chunk,
            &bytes_read
        );

        if (result != FR_OK)
        {
            break;
        }

        /* Evitar aceptar archivos incompletos */
        if (bytes_read != chunk)
        {
            result = FR_DISK_ERR;
            break;
        }

        total_read += bytes_read;
    }

    /* Cerrar el archivo */
    FRESULT close_result = f_close(&file);

    if (result == FR_OK)
    {
        result = close_result;
    }

    /* Confirmar carga completa */
    if (result == FR_OK &&
        total_read == MENU_IMAGE_SIZE)
    {
        __DSB();
        menu_loaded[index] = 1U;
    }

    return result;
}

/* ===== MOSTRAR PAGINA ===== */

uint8_t MenuImages_Show(uint8_t page)
{
    if (page < 1U || page > MENU_TOTAL_PAGES)
    {
        return 0U;
    }

    uint8_t index = page - 1U;

    /* No mostrar imagenes no cargadas */
    if (!menu_loaded[index])
    {
        return 0U;
    }

    const void *source =
        (const void *)(uintptr_t)menu_addresses[index];

    void *destination =
        (void *)(uintptr_t)LCD_FRAMEBUFFER_ADDR;

    /* Copiar la imagen al framebuffer */
    memcpy(
        destination,
        source,
        MENU_IMAGE_SIZE
    );

    __DSB();

    return 1U;
}

/* ===== CONSULTAR ESTADO DE PAGINA ===== */

uint8_t MenuImages_IsLoaded(uint8_t page)
{
    if (page < 1U || page > MENU_TOTAL_PAGES)
    {
        return 0U;
    }

    return menu_loaded[page - 1U];
}
