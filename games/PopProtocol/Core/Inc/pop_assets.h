#ifndef POP_ASSETS_H
#define POP_ASSETS_H
#include <stdint.h>
typedef struct {const uint16_t *pixels;const uint8_t *mask;uint8_t size;} PopSprite;
extern const PopSprite pop_sprites[8];
extern const uint16_t pop_cover[320*240];
extern const uint16_t pop_instructions[320*240];
extern const uint16_t pop_menu[320*240];
extern const uint16_t pop_field[320*240];
#endif
