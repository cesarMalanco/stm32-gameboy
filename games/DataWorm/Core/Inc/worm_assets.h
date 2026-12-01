#ifndef WORM_ASSETS_H
#define WORM_ASSETS_H
#include <stdint.h>
#define FOOD_W 12
#define FOOD_H 12
extern const uint16_t worm_cover[76800],worm_instructions[76800],worm_field[76800];
extern const uint16_t worm_food[FOOD_W*FOOD_H];
extern const uint8_t worm_food_mask[FOOD_W*FOOD_H];
#endif
