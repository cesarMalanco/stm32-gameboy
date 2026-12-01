#ifndef RUN_ASSETS_H
#define RUN_ASSETS_H
#include <stdint.h>
extern const uint16_t run_cover[76800];
extern const uint16_t run_background[76800];
extern const uint16_t run_mode[76800];
extern const uint16_t run_instructions[76800];
extern const uint16_t run_dino0[1764];
extern const uint8_t run_dino0_mask[1764];
extern const uint16_t run_dino1[1764];
extern const uint8_t run_dino1_mask[1764];
#include "run_game.h"
extern const uint16_t run_barrel[RUN_BARREL_W*RUN_BARREL_H];
extern const uint8_t run_barrel_mask[RUN_BARREL_W*RUN_BARREL_H];
extern const uint16_t run_ptero[RUN_PTERO_W*RUN_PTERO_H];
extern const uint8_t run_ptero_mask[RUN_PTERO_W*RUN_PTERO_H];
#endif
