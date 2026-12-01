
#ifndef MENU_IMAGES_H
#define MENU_IMAGES_H

#include <stdint.h>
#include "ff.h"

/* ===== CONFIGURACION DE IMAGENES ===== */

#define MENU_IMAGE_WIDTH    240U
#define MENU_IMAGE_HEIGHT   320U
#define MENU_IMAGE_SIZE     153600U

#define MENU_TOTAL_PAGES    3U

/* ===== FUNCIONES PUBLICAS ===== */

/*
 * Cargar una imagen RAW RGB565 desde FatFs
 * a su region correspondiente de SDRAM.
 *
 * page: 1, 2 o 3
 * filename: ruta del archivo en microSD
 *
 * Devuelve FR_OK si la carga fue correcta.
 */
FRESULT MenuImages_Load(
    uint8_t page,
    const char *filename
);

/*
 * Mostrar una pagina previamente cargada.
 *
 * Devuelve 1 si se mostro correctamente.
 * Devuelve 0 si la pagina no esta cargada
 * o el numero es invalido.
 */
uint8_t MenuImages_Show(uint8_t page);

/*
 * Consultar si una pagina esta cargada.
 */
uint8_t MenuImages_IsLoaded(uint8_t page);

#endif /* MENU_IMAGES_H */
